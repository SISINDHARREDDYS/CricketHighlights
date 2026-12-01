#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"
#include "validation.h"
#include "highlights.h"


/* Find the match associated with an event ID. */
static int eventBelongsToMatch(
    const struct Database *database,
    int event_id,
    int match_id
)
{
    for (int i = 0; i < database->event_count; i++) {

        if (database->events[i].event_id == event_id &&
            database->events[i].match_id == match_id) {

            return 1;
        }
    }

    return 0;
}


/* Count expected boundaries directly from delivery records. */
static int countExpectedBoundaries(
    const struct Database *database,
    int match_id
)
{
    int count = 0;

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id == match_id &&
            (event->batter_runs == 4 || event->batter_runs == 6)) {

            count++;
        }
    }

    return count;
}


/* Count expected wickets directly from dismissal records. */
static int countExpectedWickets(
    const struct Database *database,
    int match_id
)
{
    int count = 0;

    for (int i = 0; i < database->dismissal_count; i++) {

        if (eventBelongsToMatch(
                database,
                database->dismissals[i].event_id,
                match_id
            )) {

            count++;
        }
    }

    return count;
}

/* Count expected batting milestones from delivery records. */
static int countExpectedMilestones(
    const struct Database *database,
    int match_id
)
{
    int player_runs[MAX_PLAYERS] = {0};
    int current_innings = 0;
    int count = 0;

    const int milestones[] = {50, 100, 200};

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id != match_id) {
            continue;
        }

        if (event->innings_number != current_innings) {

            memset(player_runs, 0, sizeof(player_runs));

            current_innings = event->innings_number;
        }

        int player_index = findPlayerById(
            database->players,
            database->player_count,
            event->batter_id
        );

        if (player_index < 0) {
            continue;
        }

        int previous_runs = player_runs[player_index];

        player_runs[player_index] += event->batter_runs;

        int current_runs = player_runs[player_index];

        for (int j = 0; j < 3; j++) {

            if (previous_runs < milestones[j] &&
                current_runs >= milestones[j]) {

                count++;
            }
        }
    }

    return count;
}
/* Check whether a dismissal is credited to the bowler. */
static int isTestBowlerCreditedWicket(const char *dismissal_type)
{
    if (dismissal_type == NULL) {
        return 0;
    }

    return (
        strcmp(dismissal_type, "bowled") == 0 ||
        strcmp(dismissal_type, "caught") == 0 ||
        strcmp(dismissal_type, "caught and bowled") == 0 ||
        strcmp(dismissal_type, "lbw") == 0 ||
        strcmp(dismissal_type, "stumped") == 0
    );
}


/* Independently count expected hat-tricks for a match. */
static int countExpectedHatTricks(
    const struct Database *database,
    int match_id
)
{
    int count = 0;

    for (int inning_index = 0;
         inning_index < database->innings_count;
         inning_index++) {

        const struct Innings *innings =
            &database->innings[inning_index];

        if (innings->match_id != match_id) {
            continue;
        }

        int bowler_streak[MAX_PLAYERS] = {0};

        for (int i = 0; i < database->event_count; i++) {

            const struct BallEvent *event =
                &database->events[i];

            if (event->match_id != match_id ||
                event->innings_number != innings->innings_number) {

                continue;
            }

            int bowler_index = findPlayerById(
                database->players,
                database->player_count,
                event->bowler_id
            );

            if (bowler_index < 0 ||
                bowler_index >= MAX_PLAYERS) {

                continue;
            }

            int credited_wicket = 0;

            for (int j = 0;
                 j < database->dismissal_count;
                 j++) {

                const struct Dismissal *dismissal =
                    &database->dismissals[j];

                if (dismissal->event_id == event->event_id &&
                    isTestBowlerCreditedWicket(
                        dismissal->dismissal_type)) {

                    credited_wicket = 1;
                    break;
                }
            }

            if (credited_wicket) {
                bowler_streak[bowler_index]++;
            } else {
                bowler_streak[bowler_index] = 0;
            }

            if (bowler_streak[bowler_index] == 3) {
                count++;
            }
        }
    }

    return count;
}
/*
 * Independently verify whether an over qualifies as a maiden.
 *
 * Also verifies that final_event_id is the last delivery
 * and bowler_id is the bowler responsible for the over.
 */
static int isExpectedMaidenOver(
    const struct Database *database,
    int match_id,
    int innings_number,
    int over_number,
    int final_event_id,
    const char *bowler_id
)
{
    int match_index = findMatchById(
        database->matches,
        database->match_count,
        match_id
    );

    if (match_index == -1) {
        return 0;
    }

    int balls_per_over =
        database->matches[match_index].balls_per_over;

    int legal_balls = 0;
    int bowler_runs = 0;
    int last_event_id = 0;

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id != match_id ||
            event->innings_number != innings_number ||
            event->over_number != over_number) {

            continue;
        }

        if (strcmp(event->bowler_id, bowler_id) != 0) {
            return 0;
        }

        if (event->is_legal_delivery == 1) {
            legal_balls++;
        }

        bowler_runs +=
            event->batter_runs +
            event->wide_runs +
            event->noball_runs;

        last_event_id = event->event_id;
    }

    return (
        legal_balls == balls_per_over &&
        bowler_runs == 0 &&
        last_event_id == final_event_id
    );
}
/*
 * Independently count all maiden overs in a match.
 */
static int countExpectedMaidenOvers(
    const struct Database *database,
    int match_id
)
{
    int count = 0;

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id != match_id) {
            continue;
        }

        /*
         * Only inspect the final delivery of each over.
         */
        int is_last_delivery = 1;

        for (int j = i + 1; j < database->event_count; j++) {

            const struct BallEvent *next =
                &database->events[j];

            if (next->match_id == match_id &&
                next->innings_number == event->innings_number &&
                next->over_number == event->over_number) {

                is_last_delivery = 0;
                break;
            }
        }

        if (!is_last_delivery) {
            continue;
        }

        if (isExpectedMaidenOver(
                database,
                match_id,
                event->innings_number,
                event->over_number,
                event->event_id,
                event->bowler_id
            )) {

            count++;
        }
    }

    return count;
}


/*
 * Independently verify whether an over qualifies as expensive.
 *
 * Verifies:
 * 1. The over is complete.
 * 2. The same bowler delivered the entire over.
 * 3. The bowler conceded at least EXPENSIVE_OVER_RUNS.
 * 4. The referenced event is the final delivery.
 */
static int isExpectedExpensiveOver(
    const struct Database *database,
    int match_id,
    int innings_number,
    int over_number,
    int final_event_id,
    const char *bowler_id
)
{
    int match_index = findMatchById(
        database->matches,
        database->match_count,
        match_id
    );

    if (match_index == -1) {
        return 0;
    }

    int balls_per_over =
        database->matches[match_index].balls_per_over;

    int legal_balls = 0;
    int bowler_runs = 0;
    int last_event_id = 0;

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id != match_id ||
            event->innings_number != innings_number ||
            event->over_number != over_number) {

            continue;
        }

        if (strcmp(event->bowler_id, bowler_id) != 0) {
            return 0;
        }

        if (event->is_legal_delivery == 1) {
            legal_balls++;
        }

        bowler_runs +=
            event->batter_runs +
            event->wide_runs +
            event->noball_runs;

        last_event_id = event->event_id;
    }

    return (
        legal_balls == balls_per_over &&
        bowler_runs >= EXPENSIVE_OVER_RUNS &&
        last_event_id == final_event_id
    );
}


/* Independently count all expensive overs in a match. */
static int countExpectedExpensiveOvers(
    const struct Database *database,
    int match_id
)
{
    int count = 0;

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id != match_id) {
            continue;
        }

        /* Only inspect the final delivery of each over. */
        int is_last_delivery = 1;

        for (int j = i + 1; j < database->event_count; j++) {

            const struct BallEvent *next =
                &database->events[j];

            if (next->match_id == match_id &&
                next->innings_number == event->innings_number &&
                next->over_number == event->over_number) {

                is_last_delivery = 0;
                break;
            }
        }

        if (!is_last_delivery) {
            continue;
        }

        if (isExpectedExpensiveOver(
                database,
                match_id,
                event->innings_number,
                event->over_number,
                event->event_id,
                event->bowler_id
            )) {

            count++;
        }
    }

    return count;
}
/*
 * Independently count expected partnership milestones.
 *
 * Partnership runs include all runs recorded on a delivery.
 * A wicket delivery contributes its runs before the
 * partnership is reset.
 */
static int countExpectedPartnerships(
    const struct Database *database,
    int match_id
)
{
    int count = 0;

    for (int inning_index = 0;
         inning_index < database->innings_count;
         inning_index++) {

        const struct Innings *innings =
            &database->innings[inning_index];

        if (innings->match_id != match_id) {
            continue;
        }

        int partnership_runs = 0;
        int next_milestone = PARTNERSHIP_MILESTONE_RUNS;

        for (int i = 0; i < database->event_count; i++) {

            const struct BallEvent *event =
                &database->events[i];

            if (event->match_id != match_id ||
                event->innings_number != innings->innings_number) {

                continue;
            }

            partnership_runs += event->total_runs;

            while (partnership_runs >= next_milestone) {

                count++;

                next_milestone += PARTNERSHIP_MILESTONE_RUNS;
            }

            /* Check whether this delivery contains a dismissal. */
            int wicket_fell = 0;

            for (int j = 0; j < database->dismissal_count; j++) {

                if (database->dismissals[j].event_id ==
                    event->event_id) {

                    wicket_fell = 1;
                    break;
                }
            }

            if (wicket_fell) {

                partnership_runs = 0;
                next_milestone = PARTNERSHIP_MILESTONE_RUNS;
            }
        }
    }

    return count;
}

/* Test generated highlights for one match. */
static int testMatch(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[]
)
{
    int generated_count = generateAllHighlights(
        database,
        match_id,
        highlights,
        MAX_HIGHLIGHTS
    );

    if (generated_count < 0) {

        printf("[FAIL] Highlight generation failed for match %d.\n",
               match_id);

        return 0;
    }

    int expected_boundaries =
        countExpectedBoundaries(database, match_id);

    int expected_wickets =
        countExpectedWickets(database, match_id);

    int expected_milestones =
    countExpectedMilestones(database, match_id);

    int expected_hat_tricks =
    countExpectedHatTricks(database, match_id);

    int expected_maiden_overs =
    countExpectedMaidenOvers(database, match_id);

    int expected_expensive_overs =
    countExpectedExpensiveOvers(database, match_id);

    int expected_partnerships =
    countExpectedPartnerships(database, match_id);

    int expected_match_results = 1;

    int actual_boundaries = 0;
    int actual_wickets = 0;
    int actual_milestones = 0;
    int actual_hat_tricks = 0;
    int actual_maiden_overs = 0;
    int actual_expensive_overs = 0;
    int actual_partnerships = 0;
    int actual_match_results = 0;


    /* Inspect every generated highlight. */
    for (int i = 0; i < generated_count; i++) {

        const struct Highlight *highlight = &highlights[i];

        if (highlight->match_id != match_id) {

            printf("[FAIL] Incorrect match ID in highlight.\n");
            return 0;
        }

        if (highlight->highlight_id != i + 1) {

            printf("[FAIL] Incorrect highlight ID sequence.\n");
            return 0;
        }

        if (highlight->type == BOUNDARY) {
            actual_boundaries++;
        }
        else if (highlight->type == WICKET_HIGHLIGHT) {
            actual_wickets++;
        }
                else if (highlight->type == MILESTONE) {
            actual_milestones++;
        }
        else if (highlight->type == HAT_TRICK) {

            actual_hat_tricks++;

            /*
             * Find the event referenced by this highlight.
             */
            int event_found = 0;

            for (int j = 0; j < database->event_count; j++) {

                const struct BallEvent *event =
                    &database->events[j];

                if (event->event_id == highlight->event_id &&
                    event->match_id == match_id &&
                    event->innings_number == highlight->innings_number) {

                    event_found = 1;

                    if (strcmp(
                            event->bowler_id,
                            highlight->player_id
                        ) != 0) {

                        printf("[FAIL] Hat-trick bowler ID mismatch.\n");
                        return 0;
                    }

                    break;
                }
            }

            if (!event_found) {
                printf("[FAIL] Hat-trick event not found.\n");
                return 0;
            }
        }
        else if (highlight->type == MAIDEN_OVER) {
          actual_maiden_overs++;
          int event_found = 0;
          for (int j = 0; j < database->event_count; j++) {
          const struct BallEvent *event =
            &database->events[j];
          if (event->event_id == highlight->event_id &&
            event->match_id == match_id &&
            event->innings_number == highlight->innings_number) {

              event_found = 1;
              if (!isExpectedMaidenOver(
                    database,
                    match_id,
                    event->innings_number,
                    event->over_number,
                    event->event_id,
                    highlight->player_id )) {
                printf("[FAIL] Invalid maiden-over details.\n");
                return 0;
            }
            break;
        }
    }
    if (!event_found) {
        printf("[FAIL] Maiden-over event not found.\n");
        return 0;
    }
  }
  else if (highlight->type == EXPENSIVE_OVER) {

    actual_expensive_overs++;

    int event_found = 0;

    for (int j = 0; j < database->event_count; j++) {

        const struct BallEvent *event =
            &database->events[j];

        if (event->event_id == highlight->event_id &&
            event->match_id == match_id &&
            event->innings_number == highlight->innings_number) {

            event_found = 1;

            if (!isExpectedExpensiveOver(
                    database,
                    match_id,
                    event->innings_number,
                    event->over_number,
                    event->event_id,
                    highlight->player_id
                )) {

                printf("[FAIL] Invalid expensive-over details.\n");
                return 0;
            }

            break;
        }
    }

    if (!event_found) {
        printf("[FAIL] Expensive-over event not found.\n");
        return 0;
    }
}
        else if (highlight->type == PARTNERSHIP) {

            actual_partnerships++;

            int event_found = 0;

            for (int j = 0; j < database->event_count; j++) {

                const struct BallEvent *event =
                    &database->events[j];

                if (event->event_id == highlight->event_id &&
                    event->match_id == match_id &&
                    event->innings_number == highlight->innings_number) {

                    event_found = 1;

                    if (event->total_runs < 0) {
                        printf("[FAIL] Invalid partnership delivery runs.\n");
                        return 0;
                    }

                    break;
                }
            }

            if (!event_found) {
                printf("[FAIL] Partnership event not found.\n");
                return 0;
            }
        }
                else if (highlight->type == MATCH_RESULT) {

            actual_match_results++;

            /* Match-level highlights must not reference a delivery. */
            if (highlight->innings_number != 0 ||
                highlight->event_id != 0) {

                printf("[FAIL] Match result has invalid innings/event ID.\n");
                return 0;
            }

            int match_index = findMatchById(
                database->matches,
                database->match_count,
                match_id
            );

            if (match_index == -1) {
                printf("[FAIL] Match not found for result highlight.\n");
                return 0;
            }

            const struct Match *match =
                &database->matches[match_index];

            int winner_index = findTeamById(
                database->teams,
                database->team_count,
                match->winner_id
            );

            int player_index = findPlayerById(
                database->players,
                database->player_count,
                match->player_of_match_id
            );

            if (winner_index == -1 || player_index == -1) {
                printf("[FAIL] Winner or Player of the Match not found.\n");
                return 0;
            }

            if (strcmp(
                    highlight->player_id,
                    match->player_of_match_id
                ) != 0) {

                printf("[FAIL] Player of the Match ID mismatch.\n");
                return 0;
            }

            if (strstr(
                    highlight->description,
                    database->teams[winner_index].team_name
                ) == NULL) {

                printf("[FAIL] Winner name missing from result highlight.\n");
                return 0;
            }

            if (strstr(
                    highlight->description,
                    database->players[player_index].name
                ) == NULL) {

                printf("[FAIL] Player of the Match name missing.\n");
                return 0;
            }
        }
  else {
            printf("[FAIL] Unexpected highlight type.\n");
            return 0;
        }
    }

    if (actual_boundaries != expected_boundaries ||
    actual_wickets != expected_wickets ||
    actual_milestones != expected_milestones ||
    actual_hat_tricks != expected_hat_tricks ||
    actual_maiden_overs != expected_maiden_overs ||
    actual_expensive_overs != expected_expensive_overs ||
    actual_partnerships != expected_partnerships||
    actual_match_results != expected_match_results) {

        printf("\n[FAIL] Match %d\n", match_id);

        printf("Expected boundaries: %d\n", expected_boundaries);
        printf("Generated boundaries: %d\n", actual_boundaries);
        printf("Expected milestones: %d\n", expected_milestones);
        printf("Generated milestones: %d\n", actual_milestones);
        printf("Expected hat-tricks: %d\n", expected_hat_tricks);
        printf("Generated hat-tricks: %d\n", actual_hat_tricks);
        printf("Expected maiden overs: %d\n", expected_maiden_overs);
        printf("Generated maiden overs: %d\n", actual_maiden_overs);
        printf("Expected expensive overs: %d\n",expected_expensive_overs);
        printf("Generated expensive overs: %d\n",actual_expensive_overs);
        printf("Expected partnerships: %d\n", expected_partnerships);
        printf("Generated partnerships: %d\n", actual_partnerships);
        printf("Expected match results: %d\n", expected_match_results);
        printf("Generated match results: %d\n", actual_match_results);

        printf("Expected wickets: %d\n", expected_wickets);
        printf("Generated wickets: %d\n", actual_wickets);

        return 0;
    }

            printf(
        "[PASS] Match %d | Boundaries: %d | Wickets: %d | "
        "Milestones: %d | Hat-tricks: %d | "
        "Maiden Overs: %d | Expensive Overs: %d | "
        "Partnerships: %d | Match Results: %d | Total: %d\n",
        match_id,
        actual_boundaries,
        actual_wickets,
        actual_milestones,
        actual_hat_tricks,
        actual_maiden_overs,
        actual_expensive_overs,
        actual_partnerships,
        actual_match_results,
        generated_count
    );

    return 1;
}


int main(void)
{
    printf("\n========== HIGHLIGHTS ENGINE TEST ==========\n");

    struct Database *database = malloc(sizeof(struct Database));

    if (database == NULL) {

        printf("[FAIL] Database memory allocation failed.\n");
        return EXIT_FAILURE;
    }

    struct Highlight *highlights =
        malloc(sizeof(struct Highlight) * MAX_HIGHLIGHTS);

    if (highlights == NULL) {

        printf("[FAIL] Highlight memory allocation failed.\n");

        free(database);
        return EXIT_FAILURE;
    }

    initializeDatabase(database);

    printf("\n========== LOADING DATABASE ==========\n");

    if (loadDatabase(database) != 0) {

        printf("[FAIL] Database loading failed.\n");

        free(highlights);
        free(database);

        return EXIT_FAILURE;
    }

    printf("[SUCCESS] Database loaded.\n");

    printf("\n========== DATABASE VALIDATION ==========\n");

    if (validateDatabase(database) != 1) {

        printf("[FAIL] Database validation failed.\n");

        free(highlights);
        free(database);

        return EXIT_FAILURE;
    }

    printf("[SUCCESS] Database validation passed.\n");

    printf("\n========== TESTING ALL MATCHES ==========\n");

    int passed = 0;

    for (int i = 0; i < database->match_count; i++) {

        int match_id = database->matches[i].match_id;

        if (testMatch(database, match_id, highlights)) {
            passed++;
        }
    }

    printf("\n========== HIGHLIGHTS TEST SUMMARY ==========\n");

    printf("Matches tested : %d\n", database->match_count);
    printf("Matches passed: %d\n", passed);
    printf("Matches failed: %d\n", database->match_count - passed);
    int total_matches = database->match_count;

    free(highlights);
    free(database);

    if (passed != total_matches) {
        printf("\n[FAIL] HIGHLIGHTS TESTS FAILED.\n");
        return EXIT_FAILURE;
    }

    printf("\n[SUCCESS] ALL HIGHLIGHTS TESTS PASSED.\n");

    return EXIT_SUCCESS;
}
