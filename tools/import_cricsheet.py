import csv
import json
from pathlib import Path


# --------------------------------------------------
# CONFIGURATION
# --------------------------------------------------

MATCH_IDS = [
    1528707, 1528706,
    1478910, 1478909,
    1478900, 1478899,
    1496578, 1496577,
    1448358, 1448357,
    1512761, 1479580
]

SOURCE_DIR = Path("data/source/t20i_json")
OUTPUT_DIR = Path("data/historical_import")

OUTPUT_DIR.mkdir(parents=True, exist_ok=True)


# --------------------------------------------------
# CSV WRITER
# --------------------------------------------------

def write_csv(filename, headers, rows):

    path = OUTPUT_DIR / filename

    with path.open("w", newline="", encoding="utf-8") as file:

        writer = csv.DictWriter(file, fieldnames=headers)

        writer.writeheader()
        writer.writerows(rows)

    print(f"Created: {path} ({len(rows)} records)")


# --------------------------------------------------
# HELPER FUNCTIONS
# --------------------------------------------------

def get_player_id(name, registry):

    player_id = registry.get(name)

    if not player_id:
        raise ValueError(
            f"Player ID not found in registry: {name}"
        )

    return player_id


def get_date(info):

    dates = info.get("dates", [])

    if not dates:
        return ""

    return str(dates[0])


def get_outcome(info):

    outcome = info.get("outcome", {})

    winner = outcome.get("winner")

    if winner:
        return winner, "WIN"

    result = outcome.get("result", "")

    if result:
        return "", str(result).upper().replace(" ", "_")

    return "", "UNKNOWN"


# --------------------------------------------------
# MAIN IMPORT FUNCTION
# --------------------------------------------------

def import_matches():

    players = {}
    teams = {}

    matches = []
    match_players = []
    innings_rows = []
    events = []
    dismissals = []
    dismissal_fielders = []
    reviews = []
    replacements = []

    event_id = 1
    dismissal_id = 1
    review_id = 1
    replacement_id = 1

    # ----------------------------------------------
    # PROCESS EACH MATCH
    # ----------------------------------------------

    for match_id in MATCH_IDS:

        path = SOURCE_DIR / f"{match_id}.json"

        if not path.exists():
            raise FileNotFoundError(
                f"Missing match file: {path}"
            )

        with path.open(encoding="utf-8") as file:
            data = json.load(file)

        info = data["info"]

        registry = info["registry"]["people"]

        match_teams = info["teams"]

        # ------------------------------------------
        # TEAM IDENTITIES
        # ------------------------------------------

        for team_name in match_teams:
            teams[team_name] = team_name

        team_ids = {
            "Australia": 1,
            "England": 2,
            "India": 3,
            "South Africa": 4
        }

        # ------------------------------------------
        # PLAYER IDENTITIES
        # ------------------------------------------

        for team_name in match_teams:

            for player_name in info["players"][team_name]:

                player_id = get_player_id(
                    player_name, registry
                )

                players[player_id] = player_name

                match_players.append({
                    "match_id": match_id,
                    "team_id": team_ids[team_name],
                    "player_id": player_id
                })

        # ------------------------------------------
        # MATCH DETAILS
        # ------------------------------------------

        outcome_winner, result_type = get_outcome(info)

        winner_id = (
            team_ids[outcome_winner]
            if outcome_winner else ""
        )

        toss = info.get("toss", {})

        toss_winner = toss.get("winner", "")

        toss_winner_id = (
            team_ids[toss_winner]
            if toss_winner else ""
        )

        player_of_match = info.get(
            "player_of_match", []
        )

        player_of_match_id = ""

        if player_of_match:

            player_of_match_id = get_player_id(
                player_of_match[0], registry
            )

            players[player_of_match_id] = player_of_match[0]

        matches.append({
            "match_id": match_id,
            "date": get_date(info),
            "team1_id": team_ids[match_teams[0]],
            "team2_id": team_ids[match_teams[1]],
            "team1_name": match_teams[0],
            "team2_name": match_teams[1],
            "venue": info.get("venue", ""),
            "city": info.get("city", ""),
            "overs": info.get("overs", ""),
            "balls_per_over": info.get("balls_per_over", 6),
            "toss_winner_id": toss_winner_id,
            "toss_decision": toss.get("decision", ""),
            "winner_id": winner_id,
            "result_type": result_type,
            "player_of_match_id": player_of_match_id,
            "event_name": info.get("event", {}).get("name", ""),
            "season": info.get("season", "")
        })

        # ------------------------------------------
        # INNINGS
        # ------------------------------------------

        for innings_number, innings in enumerate(
            data["innings"], start=1
        ):

            batting_team = innings["team"]

            bowling_team = next(
                team for team in match_teams
                if team != batting_team
            )

            innings_rows.append({
                "match_id": match_id,
                "innings_number": innings_number,
                "batting_team_id": team_ids[batting_team],
                "bowling_team_id": team_ids[bowling_team],
                "is_super_over": int(
                    innings.get("super_over", False)
                )
            })

            delivery_index = 0

            # --------------------------------------
            # OVERS AND DELIVERIES
            # --------------------------------------

            for over in innings["overs"]:

                over_number = over["over"] + 1

                for delivery in over["deliveries"]:

                    delivery_index += 1

                    runs = delivery.get("runs", {})
                    extras_data = delivery.get("extras", {})

                    batter_name = delivery["batter"]
                    non_striker_name = delivery["non_striker"]
                    bowler_name = delivery["bowler"]

                    batter_id = get_player_id(
                        batter_name, registry
                    )

                    non_striker_id = get_player_id(
                        non_striker_name, registry
                    )

                    bowler_id = get_player_id(
                        bowler_name, registry
                    )

                    players[batter_id] = batter_name
                    players[non_striker_id] = non_striker_name
                    players[bowler_id] = bowler_name

                    batter_runs = runs.get("batter", 0)
                    total_extras = runs.get("extras", 0)
                    total_runs = runs.get("total", 0)

                    wide_runs = extras_data.get("wides", 0)
                    noball_runs = extras_data.get("noballs", 0)
                    bye_runs = extras_data.get("byes", 0)
                    legbye_runs = extras_data.get("legbyes", 0)
                    penalty_runs = extras_data.get("penalty", 0)

                    known_extras = {
                        "wides",
                        "noballs",
                        "byes",
                        "legbyes",
                        "penalty"
                    }

                    other_extras = sum(
                        value
                        for key, value in extras_data.items()
                        if key not in known_extras
                    )

                    is_legal_delivery = int(
                        wide_runs == 0 and noball_runs == 0
                    )

                    current_event_id = event_id

                    events.append({
                        "event_id": event_id,
                        "match_id": match_id,
                        "innings_number": innings_number,
                        "delivery_index": delivery_index,
                        "over_number": over_number,
                        "actual_delivery": str(
                            delivery.get("actual_delivery", "")
                        ),
                        "batter_id": batter_id,
                        "non_striker_id": non_striker_id,
                        "bowler_id": bowler_id,
                        "batter_runs": batter_runs,
                        "extras": total_extras,
                        "total_runs": total_runs,
                        "wide_runs": wide_runs,
                        "noball_runs": noball_runs,
                        "bye_runs": bye_runs,
                        "legbye_runs": legbye_runs,
                        "penalty_runs": penalty_runs,
                        "other_extras": other_extras,
                        "is_legal_delivery": is_legal_delivery
                    })

                    # ----------------------------------
                    # DISMISSALS
                    # ----------------------------------

                    for wicket in delivery.get("wickets", []):

                        player_out_name = wicket["player_out"]

                        player_out_id = get_player_id(
                            player_out_name, registry
                        )

                        players[player_out_id] = player_out_name

                        dismissals.append({
                            "dismissal_id": dismissal_id,
                            "event_id": current_event_id,
                            "player_out_id": player_out_id,
                            "dismissal_type": wicket["kind"]
                        })

                        for fielder in wicket.get("fielders", []):

                            fielder_name = fielder["name"]

                            fielder_id = get_player_id(
                                fielder_name, registry
                            )

                            players[fielder_id] = fielder_name

                            dismissal_fielders.append({
                                "dismissal_id": dismissal_id,
                                "player_id": fielder_id,
                                "is_substitute": int(
                                    fielder.get("substitute", False)
                                )
                            })

                        dismissal_id += 1

                    # ----------------------------------
                    # REVIEWS
                    # ----------------------------------

                    review_data = delivery.get("review")

                    if review_data:

                        review_list = (
                            review_data
                            if isinstance(review_data, list)
                            else [review_data]
                        )

                        for review in review_list:

                            reviews.append({
                                "review_id": review_id,
                                "match_id": match_id,
                                "innings_number": innings_number,
                                "delivery_index": delivery_index,
                                "reviewing_team": review.get("by", ""),
                                "umpire": review.get("umpire", ""),
                                "batter": review.get("batter", ""),
                                "decision": review.get("decision", ""),
                                "review_type": review.get("type", ""),
                                "umpires_call": int(
                                    review.get("umpires_call", False)
                                )
                            })

                            review_id += 1

                    # ----------------------------------
                    # REPLACEMENTS
                    # ----------------------------------

                    replacement_data = delivery.get("replacements", {})

                    if isinstance(replacement_data, dict):

                        for role, replacement_list in replacement_data.items():

                            if not isinstance(replacement_list, list):
                                continue

                            for replacement in replacement_list:

                                player_in_name = replacement["in"]
                                player_out_name = replacement["out"]

                                player_in_id = get_player_id(
                                    player_in_name, registry
                                )

                                player_out_id = get_player_id(
                                    player_out_name, registry
                                )

                                players[player_in_id] = player_in_name
                                players[player_out_id] = player_out_name

                                replacements.append({
                                    "replacement_id": replacement_id,
                                    "match_id": match_id,
                                    "innings_number": innings_number,
                                    "delivery_index": delivery_index,
                                    "player_in_id": player_in_id,
                                    "player_out_id": player_out_id,
                                    "reason": replacement.get("reason", ""),
                                    "role": replacement.get("role", role)
                                })

                                replacement_id += 1

                    event_id += 1

    # --------------------------------------------------
    # WRITE ALL CSV FILES
    # --------------------------------------------------

    write_csv(
        "players.csv",
        ["player_id", "player_name"],
        [
            {"player_id": pid, "player_name": name}
            for pid, name in sorted(players.items())
        ]
    )

    write_csv(
        "teams.csv",
        ["team_id", "team_name"],
        [
            {"team_id": index + 1, "team_name": name}
            for index, name in enumerate(sorted(teams))
        ]
    )

    write_csv(
        "matches.csv",
        [
            "match_id", "date",
            "team1_id", "team2_id",
            "team1_name", "team2_name",
            "venue", "city",
            "overs", "balls_per_over",
            "toss_winner_id", "toss_decision",
            "winner_id", "result_type",
            "player_of_match_id",
            "event_name", "season"
        ],
        matches
    )

    write_csv(
        "match_players.csv",
        ["match_id", "team_id", "player_id"],
        match_players
    )

    write_csv(
        "innings.csv",
        [
            "match_id", "innings_number",
            "batting_team_id", "bowling_team_id",
            "is_super_over"
        ],
        innings_rows
    )

    write_csv(
        "events.csv",
        [
            "event_id", "match_id", "innings_number",
            "delivery_index", "over_number", "actual_delivery",
            "batter_id", "non_striker_id", "bowler_id",
            "batter_runs", "extras", "total_runs",
            "wide_runs", "noball_runs", "bye_runs",
            "legbye_runs", "penalty_runs", "other_extras",
            "is_legal_delivery"
        ],
        events
    )

    write_csv(
        "dismissals.csv",
        [
            "dismissal_id", "event_id",
            "player_out_id", "dismissal_type"
        ],
        dismissals
    )

    write_csv(
        "dismissal_fielders.csv",
        [
            "dismissal_id", "player_id", "is_substitute"
        ],
        dismissal_fielders
    )

    write_csv(
        "reviews.csv",
        [
            "review_id", "match_id", "innings_number",
            "delivery_index", "reviewing_team",
            "umpire", "batter", "decision",
            "review_type", "umpires_call"
        ],
        reviews
    )

    write_csv(
        "replacements.csv",
        [
            "replacement_id", "match_id", "innings_number",
            "delivery_index", "player_in_id",
            "player_out_id", "reason", "role"
        ],
        replacements
    )

    # --------------------------------------------------
    # SUMMARY
    # --------------------------------------------------

    print("\n========== IMPORT SUMMARY ==========")
    print("Matches:", len(matches))
    print("Teams:", len(teams))
    print("Players:", len(players))
    print("Match-player records:", len(match_players))
    print("Innings:", len(innings_rows))
    print("Deliveries:", len(events))
    print("Dismissals:", len(dismissals))
    print("Dismissal fielders:", len(dismissal_fielders))
    print("Reviews:", len(reviews))
    print("Replacements:", len(replacements))

    print("\nHistorical import completed.")


# --------------------------------------------------
# PROGRAM ENTRY POINT
# --------------------------------------------------

if __name__ == "__main__":

    try:
        import_matches()

    except Exception as error:
        print("\nIMPORT FAILED!")
        print("Reason:", error)
        raise
