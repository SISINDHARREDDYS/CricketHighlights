#include <stdio.h>
#include <string.h>

#include "analytics.h"

/* Initialize batting statistics */
void initializeBattingStats(struct BattingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    memset(stats, 0, sizeof(struct BattingStats));
}
void initializeBowlingStats(struct BowlingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    memset(stats, 0, sizeof(struct BowlingStats));
}
void initializeFieldingStats(struct FieldingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    memset(stats, 0, sizeof(struct FieldingStats));
}

int calculateBattingStats(
    const struct Database *database,
    int match_id,
    int innings_number,
    const char *player_id,
    struct BattingStats *stats)
{
    if (database == NULL || player_id == NULL || stats == NULL) {
        return -1;
    }

    if (player_id[0] == '\0' ||
        strlen(player_id) >= sizeof(stats->player_id)) {
        return -1;
    }

    initializeBattingStats(stats);

    snprintf(stats->player_id,
             sizeof(stats->player_id),
             "%s",
             player_id);

    /* Process every delivery in the selected innings. */
    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        /* Ignore deliveries from other matches or innings. */
        if (event->match_id != match_id ||
            event->innings_number != innings_number) {
            continue;
        }

        /* Only process deliveries faced by this batter. */
        if (strcmp(event->batter_id, player_id) != 0) {
            continue;
        }

        /* Add runs scored by the batter. */
        stats->runs += event->batter_runs;

        /* A wide does not count as a ball faced. */
        if (event->wide_runs == 0) {
            stats->balls_faced++;
        }

        /* Count boundaries scored off the bat. */
        if (event->batter_runs == 4) {
            stats->fours++;
        }

        if (event->batter_runs == 6) {
            stats->sixes++;
        }

        /* Check whether this delivery dismissed the batter. */
        for (int j = 0; j < database->dismissal_count; j++) {

            const struct Dismissal *dismissal =
                &database->dismissals[j];

            if (dismissal->event_id == event->event_id &&
                strcmp(dismissal->player_out_id, player_id) == 0) {

                stats->is_out = 1;

                snprintf(stats->dismissal_type,
                         sizeof(stats->dismissal_type),
                         "%s",
                         dismissal->dismissal_type);

                break;
            }
        }
    }

    /* Calculate strike rate safely. */
    if (stats->balls_faced > 0) {
        stats->strike_rate =
            ((float)stats->runs / stats->balls_faced) * 100.0f;
    }

    return 0;
}

int calculateBowlingStats(
    const struct Database *database,
    int match_id,
    int innings_number,
    const char *player_id,
    struct BowlingStats *stats)
{
    if (database == NULL || player_id == NULL || stats == NULL) {
        return -1;
    }

    if (player_id[0] == '\0' ||
        strlen(player_id) >= sizeof(stats->player_id)) {
        return -1;
    }

    initializeBowlingStats(stats);

    snprintf(stats->player_id,
             sizeof(stats->player_id),
             "%s",
             player_id);

    /* Process every delivery in the selected innings. */
    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id != match_id ||
            event->innings_number != innings_number) {
            continue;
        }

        /* Only process deliveries bowled by this player. */
        if (strcmp(event->bowler_id, player_id) != 0) {
            continue;
        }

        /* Wides and no-balls do not count as legal balls bowled. */
        if (event->is_legal_delivery) {
            stats->balls_bowled++;
        }

        /* Calculate runs charged to the bowler. */
        stats->runs_conceded +=
            event->batter_runs +
            event->wide_runs +
            event->noball_runs;
    }

    /* Determine wickets credited to the bowler. */
    for (int i = 0; i < database->dismissal_count; i++) {

        const struct Dismissal *dismissal =
            &database->dismissals[i];

        const struct BallEvent *event = NULL;

        /* Find the delivery associated with this dismissal. */
        for (int j = 0; j < database->event_count; j++) {

            if (database->events[j].event_id == dismissal->event_id) {
                event = &database->events[j];
                break;
            }
        }

        if (event == NULL) {
            continue;
        }

        if (event->match_id != match_id ||
            event->innings_number != innings_number ||
            strcmp(event->bowler_id, player_id) != 0) {
            continue;
        }

        /* Only recognized bowler-credited dismissals count. */
    if (strcmp(dismissal->dismissal_type, "bowled") == 0 ||
    strcmp(dismissal->dismissal_type, "caught") == 0 ||
    strcmp(dismissal->dismissal_type, "caught and bowled") == 0 ||
    strcmp(dismissal->dismissal_type, "lbw") == 0 ||
    strcmp(dismissal->dismissal_type, "stumped") == 0) {

     stats->wickets++;
     }
}

    /* Calculate economy safely. */
    if (stats->balls_bowled > 0) {

        const struct Match *match = NULL;

        for (int i = 0; i < database->match_count; i++) {

            if (database->matches[i].match_id == match_id) {
                match = &database->matches[i];
                break;
            }
        }

        if (match == NULL || match->balls_per_over <= 0) {
            return -1;
        }

        stats->economy =
            ((float)stats->runs_conceded /
             stats->balls_bowled) * match->balls_per_over;
    }

    return 0;
}
int calculateFieldingStats(
    const struct Database *database,
    int match_id,
    const char *player_id,
    struct FieldingStats *stats)
{
    if (database == NULL || player_id == NULL || stats == NULL) {
        return -1;
    }

    if (player_id[0] == '\0' ||
        strlen(player_id) >= sizeof(stats->player_id)) {
        return -1;
    }

    initializeFieldingStats(stats);

    snprintf(stats->player_id,
             sizeof(stats->player_id),
             "%s",
             player_id);

    /* Examine every dismissal in the database. */
    for (int i = 0; i < database->dismissal_count; i++) {

        const struct Dismissal *dismissal =
            &database->dismissals[i];

        const struct BallEvent *event = NULL;

        /* Find the delivery associated with this dismissal. */
        for (int j = 0; j < database->event_count; j++) {

            if (database->events[j].event_id == dismissal->event_id) {
                event = &database->events[j];
                break;
            }
        }

        if (event == NULL || event->match_id != match_id) {
            continue;
        }

        /* Examine fielders associated with this dismissal. */
        for (int j = 0; j < database->dismissal_fielder_count; j++) {

            const struct DismissalFielder *fielder =
                &database->dismissal_fielders[j];

            if (fielder->dismissal_id != dismissal->dismissal_id ||
                strcmp(fielder->player_id, player_id) != 0) {
                continue;
            }

            if (strcmp(dismissal->dismissal_type, "caught") == 0 ||
                strcmp(dismissal->dismissal_type, "caught and bowled") == 0) {

                stats->catches++;
            }
            else if (strcmp(dismissal->dismissal_type, "run out") == 0) {

                stats->run_outs++;
            }
            else if (strcmp(dismissal->dismissal_type, "stumped") == 0) {

                stats->stumpings++;
            }
        }
    }

    return 0;
}
void displayBattingStats(const struct BattingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    printf("\n========== BATTING STATISTICS ==========\n");

    printf("Player ID: %s\n", stats->player_id);
    printf("Runs: %d\n", stats->runs);
    printf("Balls Faced: %d\n", stats->balls_faced);
    printf("Fours: %d\n", stats->fours);
    printf("Sixes: %d\n", stats->sixes);
    printf("Strike Rate: %.2f\n", stats->strike_rate);

    printf("Status: %s\n", stats->is_out ? "OUT" : "NOT OUT");

    if (stats->is_out) {
        printf("Dismissal: %s\n", stats->dismissal_type);
    }

    printf("========================================\n");
}
void displayBowlingStats(const struct BowlingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    printf("\n========== BOWLING STATISTICS ==========\n");

    printf("Player ID: %s\n", stats->player_id);
    printf("Legal Balls Bowled: %d\n", stats->balls_bowled);
    printf("Runs Conceded: %d\n", stats->runs_conceded);
    printf("Wickets: %d\n", stats->wickets);
    printf("Economy: %.2f\n", stats->economy);

    printf("========================================\n");
}
void displayFieldingStats(const struct FieldingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    printf("\n========== FIELDING STATISTICS ==========\n");

    printf("Player ID: %s\n", stats->player_id);
    printf("Catches: %d\n", stats->catches);
    printf("Run-outs: %d\n", stats->run_outs);
    printf("Stumpings: %d\n", stats->stumpings);

    printf("=========================================\n");
}
