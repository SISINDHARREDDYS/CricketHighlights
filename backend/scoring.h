#include "match_records.h"
#ifndef SCORING_H
#define SCORING_H

#define SCORING_PLAYER_ID_LENGTH 20
#define SCORING_DELIVERY_LENGTH 12

struct BallEvent {
    int event_id;
    int match_id;
    int innings_number;
    int delivery_index;
    int over_number;

    char actual_delivery[SCORING_DELIVERY_LENGTH];

    char batter_id[SCORING_PLAYER_ID_LENGTH];
    char non_striker_id[SCORING_PLAYER_ID_LENGTH];
    char bowler_id[SCORING_PLAYER_ID_LENGTH];

    int batter_runs;
    int extras;
    int total_runs;

    int wide_runs;
    int noball_runs;
    int bye_runs;
    int legbye_runs;
    int penalty_runs;
    int other_extras;

    int is_legal_delivery;
};

struct Innings {
    int match_id;
    int innings_number;

    int batting_team_id;
    int bowling_team_id;

    int is_super_over;

    int total_runs;
    int wickets;
    int legal_balls;
    int extras;
};

/* Initialize an empty innings. */
void initializeInnings(struct Innings *innings);

/* Calculate runs, wickets, extras and legal balls from match records. */
int calculateInningsScore(
    const struct BallEvent events[],
    int event_count,
    const struct Dismissal dismissals[],
    int dismissal_count,
    int match_id,
    int innings_number,
    struct Innings *innings
);

/* Display an innings score. */
void displayInningsScore(
    const struct Innings *innings,
    int balls_per_over
);

#endif
