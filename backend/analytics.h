#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "storage.h"

#define ANALYTICS_DISMISSAL_LENGTH 80

/* Batting statistics */
struct BattingStats {
    char player_id[PLAYER_ID_LENGTH];

    int runs;
    int balls_faced;
    int fours;
    int sixes;

    int is_out;
    char dismissal_type[ANALYTICS_DISMISSAL_LENGTH];

    float strike_rate;
};

/* Bowling statistics */
struct BowlingStats {
    char player_id[PLAYER_ID_LENGTH];

    int balls_bowled;
    int runs_conceded;
    int wickets;

    float economy;
};

/* Fielding statistics */
struct FieldingStats {
    char player_id[PLAYER_ID_LENGTH];

    int catches;
    int run_outs;
    int stumpings;
};

/* Initialize statistics */
void initializeBattingStats(struct BattingStats *stats);
void initializeBowlingStats(struct BowlingStats *stats);
void initializeFieldingStats(struct FieldingStats *stats);

/* Calculate batting statistics */
int calculateBattingStats(
    const struct Database *database,
    int match_id,
    int innings_number,
    const char *player_id,
    struct BattingStats *stats
);

/* Calculate bowling statistics */
int calculateBowlingStats(
    const struct Database *database,
    int match_id,
    int innings_number,
    const char *player_id,
    struct BowlingStats *stats
);

/* Calculate fielding statistics */
int calculateFieldingStats(
    const struct Database *database,
    int match_id,
    const char *player_id,
    struct FieldingStats *stats
);

/* Display calculated statistics */
void displayBattingStats(const struct BattingStats *stats);
void displayBowlingStats(const struct BowlingStats *stats);
void displayFieldingStats(const struct FieldingStats *stats);

#endif
