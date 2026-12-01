import json
from pathlib import Path
from collections import defaultdict

DATA_DIR = Path("data/source/t20i_json")

TARGET_TEAMS = {
    "India",
    "Australia",
    "England",
    "South Africa"
}

selected = defaultdict(list)

files = DATA_DIR.glob("*.json")

for path in files:

    try:
        with path.open(encoding="utf-8") as file:
            data = json.load(file)

        info = data.get("info", {})
        teams = info.get("teams", [])

        if len(teams) != 2:
            continue

        if not all(team in TARGET_TEAMS for team in teams):
            continue

        outcome = info.get("outcome", {})

        # For the initial collection, select completed matches
        # with a recorded winner.
        winner = outcome.get("winner")

        if winner not in teams:
            continue

        innings = data.get("innings", [])

        if len(innings) < 2:
            continue

        # Normalize matchup so India vs Australia and
        # Australia vs India belong to the same group.
        matchup = tuple(sorted(teams))

        dates = info.get("dates", [])
        date = dates[0] if dates else "Unknown"

        selected[matchup].append({
            "id": path.stem,
            "date": str(date),
            "team1": teams[0],
            "team2": teams[1],
            "winner": winner,
            "venue": info.get("venue", "Unknown"),
            "innings_count": len(innings)
        })

    except (OSError, json.JSONDecodeError) as error:
        print("Error:", path.name, error)


print("\n========== SELECTED HISTORICAL MATCHES ==========")

total = 0

for matchup in sorted(selected):

    matches = sorted(
        selected[matchup],
        key=lambda match: match["date"],
        reverse=True
    )

    print(f"\n{matchup[0]} vs {matchup[1]}")

    for match in matches[:2]:

        print(
            f"ID: {match['id']} | "
            f"Date: {match['date']} | "
            f"Winner: {match['winner']} | "
            f"Venue: {match['venue']} | "
            f"Innings: {match['innings_count']}"
        )

        total += 1

print("\nTotal selected:", total)
