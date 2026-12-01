#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage.h"
#include "validation.h"
#include "analytics.h"

/* Find a delivery using its unique event ID. */
static const struct BallEvent *findEventById(
    const struct Database *database,
    int event_id
)
{
    for (int i = 0; i < database->event_count; i++) {
        if (database->events[i].event_id == event_id) {
            return &database->events[i];
        }
    }

    return NULL;
}

/* Check whether a dismissal is credited to the bowler. */
static int isBowlerCreditedWicket(const char *type)
{
    return strcmp(type, "bowled") == 0 ||
           strcmp(type, "caught") == 0 ||
           strcmp(type, "caught and bowled") == 0 ||
           strcmp(type, "lbw") == 0 ||
           strcmp(type, "stumped") == 0;
}

int main(void)
{
    int test_passed = 1;

    int innings_tested = 0;
    int innings_passed = 0;

    int batting_tested = 0;
    int batting_passed = 0;

    int bowling_tested = 0;
    int bowling_passed = 0;

    int fielding_tested = 0;
    int fielding_passed = 0;

    struct Database *database = malloc(sizeof(struct Database));

    if (database == NULL) {
        printf("[ERROR] Memory allocation failed.\n");
        return 1;
    }

    initializeDatabase(database);

    printf("\n============================================\n");
    printf("       ALL-MATCH ANALYTICS VALIDATION\n");
    printf("============================================\n");

    /* Load historical CSV database. */
    printf("\n[1] Loading historical database...\n");

    if (loadDatabase(database) != 0) {
        printf("[FAIL] Database loading failed.\n");
        free(database);
        return 1;
    }

    printf("[PASS] Database loaded successfully.\n");

    /* Validate database relationships before analytics testing. */
    printf("\n[2] Validating database records...\n");

    if (validateDatabase(database) != 1) {
    printf("[FAIL] Database validation failed.\n");
    free(database);
    return 1;
     }

    printf("[PASS] Database validation completed.\n");

    printf("\n[3] Testing all matches and innings...\n");

    /*
     * Process every innings in the database.
     */
    for (int i = 0; i < database->innings_count; i++) {

        const struct Innings *source_innings =
            &database->innings[i];

        int match_id = source_innings->match_id;
        int innings_number = source_innings->innings_number;

        const struct Match *match = NULL;

        for (int j = 0; j < database->match_count; j++) {
            if (database->matches[j].match_id == match_id) {
                match = &database->matches[j];
                break;
            }
        }

        if (match == NULL) {
            printf("[FAIL] Match %d not found.\n", match_id);
            test_passed = 0;
            continue;
        }

        /*
         * ------------------------------------------------
         * A. INNINGS SCORE VALIDATION
         * ------------------------------------------------
         */

        int expected_runs = 0;
        int expected_extras = 0;
        int expected_legal_balls = 0;
        int expected_wickets = 0;

        for (int j = 0; j < database->event_count; j++) {

            const struct BallEvent *event =
                &database->events[j];

            if (event->match_id != match_id ||
                event->innings_number != innings_number) {
                continue;
            }

            expected_runs += event->total_runs;
            expected_extras += event->extras;
            expected_legal_balls += event->is_legal_delivery;
        }

        for (int j = 0; j < database->dismissal_count; j++) {

            const struct Dismissal *dismissal =
                &database->dismissals[j];

            const struct BallEvent *event =
                findEventById(database, dismissal->event_id);

            if (event == NULL) {
                continue;
            }

            if (event->match_id == match_id &&
                event->innings_number == innings_number) {
                expected_wickets++;
            }
        }

        struct Innings calculated_innings;
        initializeInnings(&calculated_innings);

        int innings_result = calculateInningsScore(
            database->events,
            database->event_count,
            database->dismissals,
            database->dismissal_count,
            match_id,
            innings_number,
            &calculated_innings
        );

        innings_tested++;

        int innings_ok =
            innings_result == 0 &&
            calculated_innings.total_runs == expected_runs &&
            calculated_innings.extras == expected_extras &&
            calculated_innings.legal_balls == expected_legal_balls &&
            calculated_innings.wickets == expected_wickets;

        if (innings_ok) {
            innings_passed++;
            printf(
                "[PASS] Match %d | Innings %d | Score: %d/%d\n",
                match_id,
                innings_number,
                calculated_innings.total_runs,
                calculated_innings.wickets
            );
        } else {
            test_passed = 0;

            printf(
                "[FAIL] Match %d | Innings %d\n",
                match_id,
                innings_number
            );

            printf(
                "       Expected: %d/%d, Extras: %d, Legal balls: %d\n",
                expected_runs,
                expected_wickets,
                expected_extras,
                expected_legal_balls
            );

            printf(
                "       Actual:   %d/%d, Extras: %d, Legal balls: %d\n",
                calculated_innings.total_runs,
                calculated_innings.wickets,
                calculated_innings.extras,
                calculated_innings.legal_balls
            );
        }

        /*
         * ------------------------------------------------
         * B. BATTING ANALYTICS VALIDATION
         * ------------------------------------------------
         */

        int expected_batter_runs = 0;
        int expected_balls_faced = 0;
        int expected_fours = 0;
        int expected_sixes = 0;

        for (int j = 0; j < database->event_count; j++) {

            const struct BallEvent *event =
                &database->events[j];

            if (event->match_id != match_id ||
                event->innings_number != innings_number) {
                continue;
            }

            expected_batter_runs += event->batter_runs;

            if (event->wide_runs == 0) {
                expected_balls_faced++;
            }

            if (event->batter_runs == 4) {
                expected_fours++;
            }

            if (event->batter_runs == 6) {
                expected_sixes++;
            }
        }

        int calculated_batter_runs = 0;
        int calculated_balls_faced = 0;
        int calculated_fours = 0;
        int calculated_sixes = 0;

        /*
         * Find every player belonging to the batting team
         * for this match and calculate their batting stats.
         */
        for (int j = 0; j < database->match_player_count; j++) {

            const struct MatchPlayer *match_player =
                &database->match_players[j];

            if (match_player->match_id != match_id ||
                match_player->team_id != source_innings->batting_team_id) {
                continue;
            }

            struct BattingStats stats;

            if (calculateBattingStats(
                    database,
                    match_id,
                    innings_number,
                    match_player->player_id,
                    &stats
                ) != 0) {

                printf(
                    "[FAIL] Batting calculation failed: Match %d, Innings %d\n",
                    match_id,
                    innings_number
                );

                test_passed = 0;
                continue;
            }

            calculated_batter_runs += stats.runs;
            calculated_balls_faced += stats.balls_faced;
            calculated_fours += stats.fours;
            calculated_sixes += stats.sixes;
        }

        batting_tested++;

        int batting_ok =
            calculated_batter_runs == expected_batter_runs &&
            calculated_balls_faced == expected_balls_faced &&
            calculated_fours == expected_fours &&
            calculated_sixes == expected_sixes;

        if (batting_ok) {
            batting_passed++;
        } else {
            test_passed = 0;

            printf(
                "[FAIL] Batting analytics: Match %d, Innings %d\n",
                match_id,
                innings_number
            );

            printf(
                "       Runs expected/actual: %d/%d\n",
                expected_batter_runs,
                calculated_batter_runs
            );

            printf(
                "       Balls expected/actual: %d/%d\n",
                expected_balls_faced,
                calculated_balls_faced
            );

            printf(
                "       Fours expected/actual: %d/%d\n",
                expected_fours,
                calculated_fours
            );

            printf(
                "       Sixes expected/actual: %d/%d\n",
                expected_sixes,
                calculated_sixes
            );
        }

        /*
         * ------------------------------------------------
         * C. BOWLING ANALYTICS VALIDATION
         * ------------------------------------------------
         */

        int expected_bowling_runs = 0;
        int expected_bowling_balls = 0;
        int expected_bowler_wickets = 0;

        for (int j = 0; j < database->event_count; j++) {

            const struct BallEvent *event =
                &database->events[j];

            if (event->match_id != match_id ||
                event->innings_number != innings_number) {
                continue;
            }

            /*
             * Bowling runs exclude byes, leg-byes,
             * penalty runs and other non-bowler extras.
             */
            expected_bowling_runs +=
                event->total_runs -
                event->bye_runs -
                event->legbye_runs -
                event->penalty_runs -
                event->other_extras;

            expected_bowling_balls += event->is_legal_delivery;
        }

        int calculated_bowling_runs = 0;
        int calculated_bowling_balls = 0;
        int calculated_bowler_wickets = 0;

        /*
         * Calculate bowling stats for every player
         * in the bowling team's match roster.
         */
        for (int j = 0; j < database->match_player_count; j++) {

            const struct MatchPlayer *match_player =
                &database->match_players[j];

            if (match_player->match_id != match_id ||
                match_player->team_id != source_innings->bowling_team_id) {
                continue;
            }

            struct BowlingStats stats;

            if (calculateBowlingStats(
                    database,
                    match_id,
                    innings_number,
                    match_player->player_id,
                    &stats
                ) != 0) {

                printf(
                    "[FAIL] Bowling calculation failed: Match %d, Innings %d\n",
                    match_id,
                    innings_number
                );

                test_passed = 0;
                continue;
            }

            calculated_bowling_runs += stats.runs_conceded;
            calculated_bowling_balls += stats.balls_bowled;
            calculated_bowler_wickets += stats.wickets;
        }

        /*
         * Independently calculate the number of wickets
         * credited to bowlers.
         */
        for (int j = 0; j < database->dismissal_count; j++) {

            const struct Dismissal *dismissal =
                &database->dismissals[j];

            const struct BallEvent *event =
                findEventById(database, dismissal->event_id);

            if (event == NULL) {
                continue;
            }

            if (event->match_id == match_id &&
                event->innings_number == innings_number &&
                isBowlerCreditedWicket(dismissal->dismissal_type)) {
                expected_bowler_wickets++;
            }
        }

        bowling_tested++;

        int bowling_ok =
            calculated_bowling_runs == expected_bowling_runs &&
            calculated_bowling_balls == expected_bowling_balls &&
            calculated_bowler_wickets == expected_bowler_wickets;

        if (bowling_ok) {
            bowling_passed++;
        } else {
            test_passed = 0;

            printf(
                "[FAIL] Bowling analytics: Match %d, Innings %d\n",
                match_id,
                innings_number
            );

            printf(
                "       Runs expected/actual: %d/%d\n",
                expected_bowling_runs,
                calculated_bowling_runs
            );

            printf(
                "       Balls expected/actual: %d/%d\n",
                expected_bowling_balls,
                calculated_bowling_balls
            );

            printf(
                "       Bowler wickets expected/actual: %d/%d\n",
                expected_bowler_wickets,
                calculated_bowler_wickets
            );
        }
    }

    /*
     * ------------------------------------------------
     * D. FIELDING ANALYTICS VALIDATION
     * ------------------------------------------------
     *
     * Fielding statistics are calculated at match level,
     * not innings level.
     */

    printf("\n[4] Testing fielding analytics...\n");

    for (int i = 0; i < database->match_count; i++) {

        int match_id = database->matches[i].match_id;

        int expected_catches = 0;
        int expected_run_outs = 0;
        int expected_stumpings = 0;

        int calculated_catches = 0;
        int calculated_run_outs = 0;
        int calculated_stumpings = 0;

        /*
         * Derive expected contributions from raw
         * dismissal and dismissal-fielder records.
         */
        for (int j = 0; j < database->dismissal_count; j++) {

            const struct Dismissal *dismissal =
                &database->dismissals[j];

            const struct BallEvent *event =
                findEventById(database, dismissal->event_id);

            if (event == NULL || event->match_id != match_id) {
                continue;
            }

            for (int k = 0; k < database->dismissal_fielder_count; k++) {

                const struct DismissalFielder *fielder =
                    &database->dismissal_fielders[k];

                if (fielder->dismissal_id != dismissal->dismissal_id) {
                    continue;
                }

                if (strcmp(dismissal->dismissal_type, "caught") == 0 ||
                    strcmp(dismissal->dismissal_type, "caught and bowled") == 0) {

                    expected_catches++;
                } else if (
                    strcmp(dismissal->dismissal_type, "run out") == 0
                ) {
                    expected_run_outs++;
                } else if (
                    strcmp(dismissal->dismissal_type, "stumped") == 0
                ) {
                    expected_stumpings++;
                }
            }
        }

        /*
         * Calculate fielding stats for every player.
         */
        for (int j = 0; j < database->player_count; j++) {

            struct FieldingStats stats;

            if (calculateFieldingStats(
                    database,
                    match_id,
                    database->players[j].player_id,
                    &stats
                ) != 0) {

                printf(
                    "[FAIL] Fielding calculation failed: Match %d\n",
                    match_id
                );

                test_passed = 0;
                continue;
            }

            calculated_catches += stats.catches;
            calculated_run_outs += stats.run_outs;
            calculated_stumpings += stats.stumpings;
        }

        fielding_tested++;

        int fielding_ok =
            calculated_catches == expected_catches &&
            calculated_run_outs == expected_run_outs &&
            calculated_stumpings == expected_stumpings;

        if (fielding_ok) {
            fielding_passed++;
            printf(
                "[PASS] Match %d | Fielding analytics\n",
                match_id
            );
        } else {
            test_passed = 0;

            printf(
                "[FAIL] Match %d | Fielding analytics\n",
                match_id
            );

            printf(
                "       Catches expected/actual: %d/%d\n",
                expected_catches,
                calculated_catches
            );

            printf(
                "       Run-outs expected/actual: %d/%d\n",
                expected_run_outs,
                calculated_run_outs
            );

            printf(
                "       Stumpings expected/actual: %d/%d\n",
                expected_stumpings,
                calculated_stumpings
            );
        }
    }

    /*
     * ------------------------------------------------
     * FINAL TEST SUMMARY
     * ------------------------------------------------
     */

    printf("\n============================================\n");
    printf("          ANALYTICS TEST SUMMARY\n");
    printf("============================================\n");

    printf(
        "Innings:  %d/%d passed\n",
        innings_passed,
        innings_tested
    );

    printf(
        "Batting:  %d/%d passed\n",
        batting_passed,
        batting_tested
    );

    printf(
        "Bowling:  %d/%d passed\n",
        bowling_passed,
        bowling_tested
    );

    printf(
        "Fielding: %d/%d passed\n",
        fielding_passed,
        fielding_tested
    );

    printf("--------------------------------------------\n");

    if (test_passed &&
        innings_passed == innings_tested &&
        batting_passed == batting_tested &&
        bowling_passed == bowling_tested &&
        fielding_passed == fielding_tested) {

        printf("[SUCCESS] ALL ANALYTICS TESTS PASSED.\n");

    } else {
        printf("[FAILURE] SOME ANALYTICS TESTS FAILED.\n");
    }

    printf("============================================\n");

    free(database);

    return test_passed ? 0 : 1;
}
