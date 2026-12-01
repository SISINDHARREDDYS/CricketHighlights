import json
from pathlib import Path

MATCH_IDS = [
    1528707, 1528706,
    1478910, 1478909,
    1478900, 1478899,
    1496578, 1496577,
    1448358, 1448357,
    1512761, 1479580
]

DATA_DIR = Path("data/source/t20i_json")

review_count = 0
replacement_count = 0
wicket_count = 0

print("\n========== SPECIAL CASE INSPECTION ==========")

for match_id in MATCH_IDS:

    path = DATA_DIR / f"{match_id}.json"

    with path.open(encoding="utf-8") as file:
        data = json.load(file)

    print(f"\n========== MATCH {match_id} ==========")

    info = data["info"]

    if "replacements" in info:
        print("\nMATCH REPLACEMENTS:")
        print(json.dumps(info["replacements"], indent=4))
        replacement_count += 1

    for innings_number, innings in enumerate(data["innings"], start=1):

        for over in innings["overs"]:

            for delivery in over["deliveries"]:

                if "review" in delivery:
                    review_count += 1

                    print("\nREVIEW:")
                    print("Innings:", innings_number)
                    print("Over:", over["over"])
                    print(json.dumps(delivery["review"], indent=4))

                if "replacements" in delivery:
                    replacement_count += 1

                    print("\nDELIVERY REPLACEMENTS:")
                    print(json.dumps(delivery["replacements"], indent=4))

                if "wickets" in delivery:
                    for wicket in delivery["wickets"]:
                        wicket_count += 1

                        print("\nWICKET:")
                        print(json.dumps(wicket, indent=4))

print("\n========== TOTALS ==========")
print("Reviews:", review_count)
print("Replacement records:", replacement_count)
print("Wickets:", wicket_count)
