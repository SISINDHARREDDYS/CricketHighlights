import csv
import json
from pathlib import Path
from collections import defaultdict


BASE_DIR = Path("data")
IMPORT_DIR = BASE_DIR / "historical_import"
SOURCE_DIR = BASE_DIR / "source/t20i_json"

MATCH_IDS = [
    1528707, 1528706,
    1478910, 1478909,
    1478900, 1478899,
    1496578, 1496577,
    1448358, 1448357,
    1512761, 1479580
]


def read_csv(filename):

    path = IMPORT_DIR / filename

    with path.open(encoding="utf-8", newline="") as file:
        return list(csv.DictReader(file))


def check(condition, message):

    if condition:
        print("[PASS]", message)
    else:
        print("[FAIL]", message)


def main():

    print("\n========== LOADING CSV FILES ==========")

    players = read_csv("players.csv")
    teams = read_csv("teams.csv")
    matches = read_csv("matches.csv")
    match_players = read_csv("match_players.csv")
    innings = read_csv("innings.csv")
    events = read_csv("events.csv")
    dismissals = read_csv("dismissals.csv")
    fielders = read_csv("dismissal_fielders.csv")
    reviews = read_csv("reviews.csv")
    replacements = read_csv("replacements.csv")

    print("\n========== RECORD COUNT VALIDATION ==========")

    check(len(matches) == 12, "12 matches")
    check(len(teams) == 4, "4 teams")
    check(len(innings) == 24, "24 innings")
    check(len(events) == 2691, "2691 deliveries")
    check(len(dismissals) == 158, "158 dismissals")
    check(len(reviews) == 22, "22 reviews")
    check(len(replacements) == 1, "1 replacement")
    check(len(match_players) == 264, "264 match-player records")

    # ------------------------------------------
    # UNIQUE ID VALIDATION
    # ------------------------------------------

    print("\n========== UNIQUE ID VALIDATION ==========")

    def unique(records, field):
        values = [record[field] for record in records]
        return len(values) == len(set(values))

    check(unique(players, "player_id"), "Unique player IDs")
    check(unique(teams, "team_id"), "Unique team IDs")
    check(unique(matches, "match_id"), "Unique match IDs")
    check(unique(events, "event_id"), "Unique event IDs")
    check(unique(dismissals, "dismissal_id"), "Unique dismissal IDs")
    check(unique(reviews, "review_id"), "Unique review IDs")
    check(
        unique(replacements, "replacement_id"),
        "Unique replacement IDs"
    )

    # ------------------------------------------
    # BUILD ID LOOKUP SETS
    # ------------------------------------------

    player_ids = {row["player_id"] for row in players}
    team_ids = {row["team_id"] for row in teams}
    match_ids = {row["match_id"] for row in matches}
    event_ids = {row["event_id"] for row in events}
    dismissal_ids = {row["dismissal_id"] for row in dismissals}

    event_lookup = {}

    for event in events:
        key = (
            event["match_id"],
            event["innings_number"],
            event["delivery_index"]
        )
        event_lookup[key] = event

    # ------------------------------------------
    # FOREIGN KEY VALIDATION
    # ------------------------------------------

        print("\n========== TEAM ID CONSISTENCY ==========")

    team_name_to_id = {
        row["team_name"]: row["team_id"]
        for row in teams
    }

    match_team_ids_valid = all(
        row["team1_id"] == team_name_to_id[row["team1_name"]]
        and row["team2_id"] == team_name_to_id[row["team2_name"]]
        for row in matches
    )

    check(
        match_team_ids_valid,
        "Match team IDs match their team names"
    )

    matches_by_id = {
        row["match_id"]: row
        for row in matches
    }

    roster_team_ids_valid = all(
        row["team_id"] in {
            matches_by_id[row["match_id"]]["team1_id"],
            matches_by_id[row["match_id"]]["team2_id"]
        }
        for row in match_players
    )

    check(
        roster_team_ids_valid,
        "Every match player belongs to one of the match teams"
    )

    print("\n========== RELATIONSHIP VALIDATION ==========")

    check(
        all(row["player_id"] in player_ids for row in match_players),
        "Match-player records reference existing players"
    )

    check(
        all(row["team_id"] in team_ids for row in match_players),
        "Match-player records reference existing teams"
    )

    check(
        all(row["match_id"] in match_ids for row in match_players),
        "Match-player records reference existing matches"
    )

    check(
        all(row["match_id"] in match_ids for row in events),
        "Events reference existing matches"
    )

    check(
        all(row["batter_id"] in player_ids for row in events),
        "All batters exist"
    )

    check(
        all(row["non_striker_id"] in player_ids for row in events),
        "All non-strikers exist"
    )

    check(
        all(row["bowler_id"] in player_ids for row in events),
        "All bowlers exist"
    )

    check(
        all(row["event_id"] in event_ids for row in dismissals),
        "Dismissals reference existing events"
    )

    check(
        all(row["player_out_id"] in player_ids for row in dismissals),
        "Dismissed players exist"
    )

    check(
        all(row["dismissal_id"] in dismissal_ids for row in fielders),
        "Fielder records reference existing dismissals"
    )

    check(
        all(row["player_id"] in player_ids for row in fielders),
        "All fielders exist"
    )

    check(
        all(row["match_id"] in match_ids for row in reviews),
        "Reviews reference existing matches"
    )

    check(
        all(row["match_id"] in match_ids for row in replacements),
        "Replacements reference existing matches"
    )

    # ------------------------------------------
    # DELIVERY RELATIONSHIP VALIDATION
    # ------------------------------------------

    print("\n========== DELIVERY REFERENCE VALIDATION ==========")

    review_refs_valid = all(
        (
            row["match_id"],
            row["innings_number"],
            row["delivery_index"]
        ) in event_lookup
        for row in reviews
    )

    replacement_refs_valid = all(
        (
            row["match_id"],
            row["innings_number"],
            row["delivery_index"]
        ) in event_lookup
        for row in replacements
    )

    check(review_refs_valid, "Reviews point to existing deliveries")
    check(
        replacement_refs_valid,
        "Replacements point to existing deliveries"
    )

    # ------------------------------------------
    # SOURCE JSON VS CSV SCORE VALIDATION
    # ------------------------------------------

    print("\n========== SOURCE SCORE VALIDATION ==========")

    csv_innings = defaultdict(lambda: {
        "runs": 0,
        "batter_runs": 0,
        "extras": 0,
        "deliveries": 0
    })

    for event in events:

        key = (event["match_id"], event["innings_number"])

        csv_innings[key]["runs"] += int(event["total_runs"])
        csv_innings[key]["batter_runs"] += int(event["batter_runs"])
        csv_innings[key]["extras"] += int(event["extras"])
        csv_innings[key]["deliveries"] += 1

    csv_wickets = defaultdict(int)

    for dismissal in dismissals:

        event = next(
            row for row in events
            if row["event_id"] == dismissal["event_id"]
        )

        key = (event["match_id"], event["innings_number"])
        csv_wickets[key] += 1

    source_total_runs = 0
    source_batter_runs = 0
    source_extras = 0
    source_deliveries = 0
    source_wickets = 0

    source_matches_valid = True

    for match_id in MATCH_IDS:

        path = SOURCE_DIR / f"{match_id}.json"

        with path.open(encoding="utf-8") as file:
            data = json.load(file)

        for innings_number, source_innings in enumerate(
            data["innings"], start=1
        ):

            key = (str(match_id), str(innings_number))

            expected_runs = 0
            expected_batter_runs = 0
            expected_extras = 0
            expected_deliveries = 0
            expected_wickets = 0

            for over in source_innings["overs"]:

                for delivery in over["deliveries"]:

                    runs = delivery.get("runs", {})

                    expected_runs += runs.get("total", 0)
                    expected_batter_runs += runs.get("batter", 0)
                    expected_extras += runs.get("extras", 0)
                    expected_deliveries += 1

                    expected_wickets += len(
                        delivery.get("wickets", [])
                    )

            actual = csv_innings[key]

            valid = (
                actual["runs"] == expected_runs
                and actual["batter_runs"] == expected_batter_runs
                and actual["extras"] == expected_extras
                and actual["deliveries"] == expected_deliveries
                and csv_wickets[key] == expected_wickets
            )

            if not valid:
                source_matches_valid = False

            print(
                f"Match {match_id}, innings {innings_number}: "
                f"{actual['runs']}/{csv_wickets[key]} "
                f"| source {expected_runs}/{expected_wickets} "
                f"| {'PASS' if valid else 'FAIL'}"
            )

            source_total_runs += expected_runs
            source_batter_runs += expected_batter_runs
            source_extras += expected_extras
            source_deliveries += expected_deliveries
            source_wickets += expected_wickets

    check(source_matches_valid, "Every innings matches its source JSON")

    print("\n========== AGGREGATE TOTALS ==========")

    csv_total_runs = sum(
        int(row["total_runs"]) for row in events
    )

    csv_batter_runs = sum(
        int(row["batter_runs"]) for row in events
    )

    csv_extras = sum(
        int(row["extras"]) for row in events
    )

    check(csv_total_runs == source_total_runs, "Total runs match source")
    check(csv_batter_runs == source_batter_runs, "Batter runs match source")
    check(csv_extras == source_extras, "Extras match source")
    check(len(events) == source_deliveries, "Delivery count matches source")
    check(len(dismissals) == source_wickets, "Dismissals match source")

    print("\nCSV TOTAL RUNS:", csv_total_runs)
    print("CSV BATTER RUNS:", csv_batter_runs)
    print("CSV EXTRAS:", csv_extras)
    print("CSV DISMISSALS:", len(dismissals))

    print("\n========== VALIDATION COMPLETED ==========")


if __name__ == "__main__":
    main()
