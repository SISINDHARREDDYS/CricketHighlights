#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../backend/storage.h"
#include "../backend/validation.h"
#include "../backend/analytics.h"

/* Find a player's name using their ID. */
static const char *getPlayerName(
    const struct Database *database,
    const char *player_id)
{
    for (int i = 0; i < database->player_count; i++) {

        if (strcmp(database->players[i].player_id, player_id) == 0) {
            return database->players[i].name;
        }
    }

    return "Unknown Player";
}

int main(void)
{
    printf("\n========== ANALYTICS TEST ==========\n");

    struct Database *database = malloc(sizeof(struct Database));

    if (database == NULL) {
        printf("[ERROR] Memory allocation failed.\n");
        return 1;
    }

    initializeDatabase(database);

    if (loadDatabase(database) != 0) {
        printf("[ERROR] Database loading failed.\n");
        free(database);
        return 1;
    }

    if (!validateDatabase(database)) {
        printf("[ERROR] Database validation failed.\n");
        free(database);
        return 1;
    }

    /* Selected historical match: Australia vs India. */
    int match_id = 1478910;

    const struct Match *match = NULL;

    for (int i = 0; i < database->match_count; i++) {

        if (database->matches[i].match_id == match_id) {
            match = &database->matches[i];
            break;
        }
    }

    if (match == NULL) {
        printf("[ERROR] Selected match not found.\n");
        free(database);
        return 1;
    }

    printf("\n========== SELECTED MATCH ==========\n");
    printf("Match ID: %d\n", match->match_id);
    printf("%s vs %s\n", match->team1_name, match->team2_name);
    printf("Venue: %s\n", match->venue);

    int test_passed = 1;
    int innings_found = 0;

    /* Process both innings. */
    for (int i = 0; i < database->innings_count; i++) {

        const struct Innings *source_innings =
            &database->innings[i];

        if (source_innings->match_id != match_id) {
            continue;
        }

        innings_found++;

        printf("\n========================================\n");
        printf("               INNINGS %d\n",
               source_innings->innings_number);
        printf("========================================\n");

        printf("Batting Team ID: %d\n",
               source_innings->batting_team_id);

        /* Calculate innings total. */
        struct Innings score;

        if (calculateInningsScore(
                database->events,
                database->event_count,
                database->dismissals,
                database->dismissal_count,
                match_id,
                source_innings->innings_number,
                &score) != 0) {

            printf("[FAIL] Innings calculation failed.\n");
            test_passed = 0;
            continue;
        }
                /* Verify innings wicket calculation. */
        int expected_wickets;

        if (source_innings->innings_number == 1) {
            expected_wickets = 8;
        } else {
            expected_wickets = 10;
        }

        printf("\n---------- INNINGS SCORE VALIDATION ----------\n");

        printf("Calculated Score: %d/%d\n",
               score.total_runs,
               score.wickets);

        printf("Expected Wickets: %d\n", expected_wickets);

        if (score.wickets != expected_wickets) {
            printf("[FAIL] Innings wicket calculation is incorrect.\n");
            test_passed = 0;
        } else {
            printf("[PASS] Innings wicket calculation is correct.\n");
        }

        /* Calculate batting statistics. */
        int batting_runs = 0;

        printf("\n---------- BATTING SCORECARD ----------\n");

        for (int j = 0; j < database->match_player_count; j++) {

            const struct MatchPlayer *mp =
                &database->match_players[j];

            if (mp->match_id != match_id ||
                mp->team_id != source_innings->batting_team_id) {
                continue;
            }

            struct BattingStats batting;

            if (calculateBattingStats(
                    database,
                    match_id,
                    source_innings->innings_number,
                    mp->player_id,
                    &batting) != 0) {

                printf("[FAIL] Batting calculation failed.\n");
                test_passed = 0;
                continue;
            }

            if (batting.balls_faced == 0 &&
                batting.runs == 0 &&
                !batting.is_out) {
                continue;
            }

            batting_runs += batting.runs;

            printf("%-25s Runs: %3d  Balls: %3d  "
                   "4s: %2d  6s: %2d  SR: %.2f  %s\n",
                   getPlayerName(database, mp->player_id),
                   batting.runs,
                   batting.balls_faced,
                   batting.fours,
                   batting.sixes,
                   batting.strike_rate,
                   batting.is_out ? batting.dismissal_type : "Not out");
        }

        printf("\n---------- BOWLING SCORECARD ----------\n");

                /* Calculate expected bowling runs independently. */
        int expected_bowling_runs = 0;

        for (int i = 0; i < database->event_count; i++) {

            const struct BallEvent *event = &database->events[i];

            if (event->match_id != match_id ||
                event->innings_number != source_innings->innings_number) {
                continue;
            }

            expected_bowling_runs +=
                event->total_runs -
                event->bye_runs -
                event->legbye_runs -
                event->penalty_runs -
                event->other_extras;
        }

        int calculated_bowling_runs = 0;

        /* Find the bowling team's players. */
        for (int j = 0; j < database->match_player_count; j++) {

            const struct MatchPlayer *mp =
                &database->match_players[j];

            if (mp->match_id != match_id ||
                mp->team_id != source_innings->bowling_team_id) {
                continue;
            }

            struct BowlingStats bowling;

            if (calculateBowlingStats(
                    database,
                    match_id,
                    source_innings->innings_number,
                    mp->player_id,
                    &bowling) != 0) {

                printf("[FAIL] Bowling calculation failed.\n");
                test_passed = 0;
                continue;
            }
            calculated_bowling_runs += bowling.runs_conceded;

            if (bowling.balls_bowled == 0 &&
                bowling.wickets == 0) {
                continue;
            }

            printf("%-25s Balls: %3d  Runs: %3d  "
                   "Wickets: %2d  Economy: %.2f\n",
                   getPlayerName(database, mp->player_id),
                   bowling.balls_bowled,
                   bowling.runs_conceded,
                   bowling.wickets,
                   bowling.economy);
        }

                /* Verify bowling runs conceded. */
        printf("\n---------- BOWLING RUNS VALIDATION ----------\n");

        printf("Expected Bowling Runs: %d\n",
               expected_bowling_runs);

        printf("Calculated Bowling Runs: %d\n",
               calculated_bowling_runs);

        if (expected_bowling_runs == calculated_bowling_runs) {
            printf("[PASS] Bowling runs conceded are correct.\n");
        } else {
            printf("[FAIL] Bowling runs conceded do not match.\n");
            test_passed = 0;
        }

        /* Verify batting runs against the innings total. */
        printf("\n---------- INNINGS VALIDATION ----------\n");

        printf("Total Runs: %d\n", score.total_runs);
        printf("Extras: %d\n", score.extras);
        printf("Calculated Batter Runs: %d\n", batting_runs);

        if (batting_runs == score.total_runs - score.extras) {
            printf("[PASS] Batting runs match innings total.\n");
        } else {
            printf("[FAIL] Batting runs do not match innings total.\n");
            test_passed = 0;
        }
    }
        /* ================================================
       FIELDING ANALYTICS VALIDATION
       ================================================ */

    printf("\n========== FIELDING ANALYTICS ==========\n");

    int expected_catches = 0;
    int expected_run_outs = 0;
    int expected_stumpings = 0;

    int calculated_catches = 0;
    int calculated_run_outs = 0;
    int calculated_stumpings = 0;

    /* Derive expected fielding contributions from raw records. */
    for (int i = 0; i < database->dismissal_count; i++) {

        const struct Dismissal *dismissal =
            &database->dismissals[i];

        int dismissal_match_id = -1;

        /* Find the delivery associated with this dismissal. */
        for (int j = 0; j < database->event_count; j++) {

            if (database->events[j].event_id == dismissal->event_id) {
                dismissal_match_id = database->events[j].match_id;
                break;
            }
        }

        if (dismissal_match_id != match_id) {
            continue;
        }

        /* Count each recorded fielder contribution. */
        for (int j = 0; j < database->dismissal_fielder_count; j++) {

            const struct DismissalFielder *fielder =
                &database->dismissal_fielders[j];

            if (fielder->dismissal_id != dismissal->dismissal_id) {
                continue;
            }

            if (strcmp(dismissal->dismissal_type, "caught") == 0 ||
                strcmp(dismissal->dismissal_type, "caught and bowled") == 0) {

                expected_catches++;
            }
            else if (strcmp(dismissal->dismissal_type, "run out") == 0) {

                expected_run_outs++;
            }
            else if (strcmp(dismissal->dismissal_type, "stumped") == 0) {

                expected_stumpings++;
            }
        }
    }

    /* Calculate fielding statistics for every database player. */
    for (int i = 0; i < database->player_count; i++) {

        const struct Player *player = &database->players[i];

        struct FieldingStats fielding;

        if (calculateFieldingStats(
                database,
                match_id,
                player->player_id,
                &fielding) != 0) {

            printf("[FAIL] Fielding calculation failed for %s.\n",
                   player->name);

            test_passed = 0;
            continue;
        }

        calculated_catches += fielding.catches;
        calculated_run_outs += fielding.run_outs;
        calculated_stumpings += fielding.stumpings;

        if (fielding.catches > 0 ||
            fielding.run_outs > 0 ||
            fielding.stumpings > 0) {

            printf("%-25s Catches: %2d  Run-outs: %2d  Stumpings: %2d\n",
                   player->name,
                   fielding.catches,
                   fielding.run_outs,
                   fielding.stumpings);
        }
    }

    /* Compare calculated contributions with raw records. */
    printf("\n---------- FIELDING VALIDATION SUMMARY ----------\n");

    printf("Expected Catches:     %d | Calculated: %d\n",
           expected_catches, calculated_catches);

    printf("Expected Run-outs:    %d | Calculated: %d\n",
           expected_run_outs, calculated_run_outs);

    printf("Expected Stumpings:   %d | Calculated: %d\n",
           expected_stumpings, calculated_stumpings);

    if (expected_catches == calculated_catches) {
        printf("[PASS] Catch contributions are correct.\n");
    } else {
        printf("[FAIL] Catch contributions do not match.\n");
        test_passed = 0;
    }

    if (expected_run_outs == calculated_run_outs) {
        printf("[PASS] Run-out contributions are correct.\n");
    } else {
        printf("[FAIL] Run-out contributions do not match.\n");
        test_passed = 0;
    }

    if (expected_stumpings == calculated_stumpings) {
        printf("[PASS] Stumping contributions are correct.\n");
    } else {
        printf("[FAIL] Stumping contributions do not match.\n");
        test_passed = 0;
    }

    if (innings_found == 0) {
        printf("[FAIL] No innings found for selected match.\n");
        test_passed = 0;
    }

    printf("\n========================================\n");

    if (test_passed) {
        printf("[SUCCESS] ANALYTICS TEST PASSED.\n");
    } else {
        printf("[FAILURE] ANALYTICS TEST FAILED.\n");
    }

    printf("========================================\n");

    free(database);

    return test_passed ? 0 : 1;
}
