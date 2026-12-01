import json
from pathlib import Path
from collections import Counter

DATA_DIR = Path("data/source/t20i_json")

TARGET_TEAMS = {
    "India",
    "Australia",
    "England",
    "South Africa"
}

files = list(DATA_DIR.glob("*.json"))

eligible_matches = []
team_counts = Counter()

for file_path in files:

    try:
        with file_path.open("r", encoding="utf-8") as file:
            data = json.load(file)

        info = data.get("info", {})

        teams = info.get("teams", [])

        for team in teams:
            if team in TARGET_TEAMS:
                team_counts[team] += 1

        # Select matches played between our four target teams.
        if len(teams) != 2:
            continue

        if not all(team in TARGET_TEAMS for team in teams):
            continue

        dates = info.get("dates", [])
        date = dates[0] if dates else "Unknown"

        outcome = info.get("outcome", {})
        winner = outcome.get("winner", "No recorded winner")

        eligible_matches.append({
            "id": file_path.stem,
            "date": date,
            "team1": teams[0],
            "team2": teams[1],
            "winner": winner,
            "venue": info.get("venue", "Unknown")
        })

    except (json.JSONDecodeError, OSError, AttributeError) as error:
        print("Could not inspect:", file_path.name, error)


eligible_matches.sort(
    key=lambda match: match["date"],
    reverse=True
)

print("\n========== DATASET SUMMARY ==========")

print("Total JSON files:", len(files))

print("\nMatches involving target teams:")

for team, count in sorted(team_counts.items()):
    print(f"{team}: {count}")

print("\nMatches played exclusively between target teams:",
      len(eligible_matches))

print("\n========== HISTORICAL MATCHES ==========")

for match in eligible_matches[:40]:

    print(
        f"{match['id']} | "
        f"{match['date']} | "
        f"{match['team1']} vs {match['team2']} | "
        f"Winner: {match['winner']} | "
        f"Venue: {match['venue']}"
    )
