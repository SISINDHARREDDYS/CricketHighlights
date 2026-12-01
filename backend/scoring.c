#include "scoring.h"

#include <stdio.h>

void initializeInnings(struct Innings *innings)
{
    if (innings == NULL) {
        return;
    }

    innings->match_id = 0;
    innings->innings_number = 0;

    innings->batting_team_id = 0;
    innings->bowling_team_id = 0;

    innings->is_super_over = 0;

    innings->total_runs = 0;
    innings->wickets = 0;
    innings->legal_balls = 0;
    innings->extras = 0;
}

int calculateInningsScore(
    const struct BallEvent events[],
    int event_count,
    const struct Dismissal dismissals[],
    int dismissal_count,
    int match_id,
    int innings_number,
    struct Innings *innings
)
{
    if (events == NULL ||
        event_count < 0 ||
        dismissals == NULL ||
        dismissal_count < 0 ||
        match_id <= 0 ||
        innings_number <= 0 ||
        innings == NULL) {
        return -1;
    }

    innings->match_id = match_id;
    innings->innings_number = innings_number;

    innings->total_runs = 0;
    innings->wickets = 0;
    innings->extras = 0;
    innings->legal_balls = 0;

    /* Calculate runs, extras and legal deliveries. */
    for (int i = 0; i < event_count; i++) {

        if (events[i].match_id != match_id ||
            events[i].innings_number != innings_number) {
            continue;
        }

        innings->total_runs += events[i].total_runs;
        innings->extras += events[i].extras;

        if (events[i].is_legal_delivery == 1) {
            innings->legal_balls++;
        }
    }

    /* Count every dismissal in this innings. */
    for (int i = 0; i < dismissal_count; i++) {

        /* Find the delivery associated with this dismissal. */
        for (int j = 0; j < event_count; j++) {

            if (events[j].event_id == dismissals[i].event_id &&
                events[j].match_id == match_id &&
                events[j].innings_number == innings_number) {

                innings->wickets++;
                break;
            }
        }
    }

    return 0;
}

void displayInningsScore(
    const struct Innings *innings,
    int balls_per_over
)
{
    if (innings == NULL || balls_per_over <= 0) {
        return;
    }

    int completed_overs = innings->legal_balls / balls_per_over;
    int remaining_balls = innings->legal_balls % balls_per_over;

    printf("\n========== INNINGS SCORE ==========\n");

    printf("Match ID: %d\n", innings->match_id);
    printf("Innings: %d\n", innings->innings_number);

    printf(
        "Score: %d/%d\n",
        innings->total_runs,
        innings->wickets
    );

    printf(
        "Overs: %d.%d\n",
        completed_overs,
        remaining_balls
    );

    printf("Extras: %d\n", innings->extras);

    printf("===================================\n");
}
