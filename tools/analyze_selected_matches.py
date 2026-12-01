import json
from pathlib import Path
from collections import Counter

MATCH_IDS = [
    1528707, 1528706,
    1478910, 1478909,
    1478900, 1478899,
    1496578, 1496577,
    1448358, 1448357,
    1512761, 1479580
]

DATA_DIR = Path("data/source/t20i_json")

extra_types = Counter()
dismissal_types = Counter()
delivery_fields = Counter()
match_outcomes = Counter()
event_counts = Counter()

print("\n========== HISTORICAL MATCH ANALYSIS ==========")

for match_id in MATCH_IDS:

    path = DATA_DIR / f"{match_id}.json"

    with path.open(encoding="utf-8") as file:
        data = json.load(file)

    print("\n----------------------------------------")
    print("Match ID:", match_id)
    print("Date:", data["info"]["dates"][0])
    print("Teams:", data["info"]["teams"])

    outcome = data["info"].get("outcome", {})

    print("Winner:", outcome.get("winner", "No recorded winner"))

    for innings_number, innings in enumerate(data["innings"], start=1):

        print("\nInnings:", innings_number)
        print("Batting team:", innings["team"])

        total_deliveries = 0
        total_wickets = 0

        for over in innings["overs"]:

            for delivery in over["deliveries"]:

                total_deliveries += 1

                delivery_fields.update(delivery.keys())

                extras = delivery.get("extras", {})

                for extra_type in extras:
                    extra_types[extra_type] += 1

                wickets = delivery.get("wickets", [])

                for wicket in wickets:
                    total_wickets += 1
                    dismissal_types[wicket["kind"]] += 1

                runs = delivery.get("runs", {})

                event_counts["deliveries"] += 1
                event_counts["total_runs"] += runs.get("total", 0)
                event_counts["batter_runs"] += runs.get("batter", 0)
                event_counts["extra_runs"] += runs.get("extras", 0)

        print("Deliveries:", total_deliveries)
        print("Wickets:", total_wickets)

    match_outcomes[
        "winner" if outcome.get("winner") else "no recorded winner"
    ] += 1


print("\n\n========== SUMMARY ==========")

print("\nDelivery fields:")
for field, count in delivery_fields.items():
    print(field, ":", count)

print("\nExtras:")
for extra, count in extra_types.items():
    print(extra, ":", count)

print("\nDismissal types:")
for dismissal, count in dismissal_types.items():
    print(dismissal, ":", count)

print("\nMatch outcomes:")
for outcome, count in match_outcomes.items():
    print(outcome, ":", count)

print("\nRun totals:")
for event, count in event_counts.items():
    print(event, ":", count)
