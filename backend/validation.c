#include "validation.h"

#include <stdio.h>
#include <string.h>

/* =========================================================
   SECTION 1: BASIC EXISTENCE CHECKS
   ========================================================= */

static int playerExists(const struct Database *database,
                        const char *player_id)
{
    if (player_id == NULL || player_id[0] == '\0') {
        return 0;
    }

    for (int i = 0; i < database->player_count; i++) {
        if (strcmp(database->players[i].player_id, player_id) == 0) {
            return 1;
        }
    }

    return 0;
}


static int teamExists(const struct Database *database, int team_id)
{
    for (int i = 0; i < database->team_count; i++) {
        if (database->teams[i].team_id == team_id) {
            return 1;
        }
    }

    return 0;
}


static int matchExists(const struct Database *database, int match_id)
{
    for (int i = 0; i < database->match_count; i++) {
        if (database->matches[i].match_id == match_id) {
            return 1;
        }
    }

    return 0;
}


static int eventExists(const struct Database *database, int event_id)
{
    for (int i = 0; i < database->event_count; i++) {
        if (database->events[i].event_id == event_id) {
            return 1;
        }
    }

    return 0;
}


static int dismissalExists(const struct Database *database,
                           int dismissal_id)
{
    for (int i = 0; i < database->dismissal_count; i++) {
        if (database->dismissals[i].dismissal_id == dismissal_id) {
            return 1;
        }
    }

    return 0;
}


/* =========================================================
   SECTION 2: RELATIONSHIP HELPER FUNCTIONS
   ========================================================= */

static const struct Innings *findInnings(
    const struct Database *database,
    int match_id,
    int innings_number)
{
    for (int i = 0; i < database->innings_count; i++) {

        if (database->innings[i].match_id == match_id &&
            database->innings[i].innings_number == innings_number) {

            return &database->innings[i];
        }
    }

    return NULL;
}

static int playerBelongsToTeamInMatch(
    const struct Database *database,
    int match_id,
    int team_id,
    const char *player_id)
{
    for (int i = 0; i < database->match_player_count; i++) {

        const struct MatchPlayer *record =
            &database->match_players[i];

        if (record->match_id == match_id &&
            record->team_id == team_id &&
            strcmp(record->player_id, player_id) == 0) {

            return 1;
        }
    }

    return 0;
}


static int eventDeliveryExists(
    const struct Database *database,
    int match_id,
    int innings_number,
    int delivery_index)
{
    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (event->match_id == match_id &&
            event->innings_number == innings_number &&
            event->delivery_index == delivery_index) {

            return 1;
        }
    }

    return 0;
}


/* =========================================================
   SECTION 3: DATABASE COUNT VALIDATION
   ========================================================= */

static int validateDatabaseCounts(const struct Database *database)
{
    printf("\n========== DATABASE COUNT VALIDATION ==========\n");

    if (database->player_count < 0 ||
        database->player_count > MAX_PLAYERS) {
        printf("[FAIL] Invalid player count.\n");
        return 0;
    }

    if (database->team_count < 0 ||
        database->team_count > MAX_TEAMS) {
        printf("[FAIL] Invalid team count.\n");
        return 0;
    }

    if (database->match_count < 0 ||
        database->match_count > MAX_MATCHES) {
        printf("[FAIL] Invalid match count.\n");
        return 0;
    }

    if (database->match_player_count < 0 ||
        database->match_player_count > MAX_MATCH_PLAYERS) {
        printf("[FAIL] Invalid match-player count.\n");
        return 0;
    }

    if (database->innings_count < 0 ||
        database->innings_count > MAX_INNINGS) {
        printf("[FAIL] Invalid innings count.\n");
        return 0;
    }

    if (database->event_count < 0 ||
        database->event_count > MAX_EVENTS) {
        printf("[FAIL] Invalid event count.\n");
        return 0;
    }

    if (database->dismissal_count < 0 ||
        database->dismissal_count > MAX_DISMISSALS) {
        printf("[FAIL] Invalid dismissal count.\n");
        return 0;
    }

    if (database->dismissal_fielder_count < 0 ||
        database->dismissal_fielder_count > MAX_DISMISSAL_FIELDERS) {
        printf("[FAIL] Invalid dismissal-fielder count.\n");
        return 0;
    }

    if (database->review_count < 0 ||
        database->review_count > MAX_REVIEWS) {
        printf("[FAIL] Invalid review count.\n");
        return 0;
    }

    if (database->replacement_count < 0 ||
        database->replacement_count > MAX_REPLACEMENTS) {
        printf("[FAIL] Invalid replacement count.\n");
        return 0;
    }

    printf("[PASS] All database counts are within capacity.\n");

    return 1;
}


/* =========================================================
   SECTION 4: UNIQUE ID VALIDATION
   ========================================================= */

static int validateUniqueIDs(const struct Database *database)
{
    printf("\n========== UNIQUE ID VALIDATION ==========\n");

    /* Player IDs */

    for (int i = 0; i < database->player_count; i++) {

        for (int j = i + 1; j < database->player_count; j++) {

            if (strcmp(database->players[i].player_id,
                       database->players[j].player_id) == 0) {

                printf("[FAIL] Duplicate player ID: %s\n",
                       database->players[i].player_id);

                return 0;
            }
        }
    }

    printf("[PASS] Player IDs are unique.\n");


    /* Team IDs */

    for (int i = 0; i < database->team_count; i++) {

        for (int j = i + 1; j < database->team_count; j++) {

            if (database->teams[i].team_id ==
                database->teams[j].team_id) {

                printf("[FAIL] Duplicate team ID: %d\n",
                       database->teams[i].team_id);

                return 0;
            }
        }
    }

    printf("[PASS] Team IDs are unique.\n");


    /* Match IDs */

    for (int i = 0; i < database->match_count; i++) {

        for (int j = i + 1; j < database->match_count; j++) {

            if (database->matches[i].match_id ==
                database->matches[j].match_id) {

                printf("[FAIL] Duplicate match ID: %d\n",
                       database->matches[i].match_id);

                return 0;
            }
        }
    }

    printf("[PASS] Match IDs are unique.\n");


    /* Event IDs */

    for (int i = 0; i < database->event_count; i++) {

        for (int j = i + 1; j < database->event_count; j++) {

            if (database->events[i].event_id ==
                database->events[j].event_id) {

                printf("[FAIL] Duplicate event ID: %d\n",
                       database->events[i].event_id);

                return 0;
            }
        }
    }

    printf("[PASS] Event IDs are unique.\n");


    /* Dismissal IDs */

    for (int i = 0; i < database->dismissal_count; i++) {

        for (int j = i + 1; j < database->dismissal_count; j++) {

            if (database->dismissals[i].dismissal_id ==
                database->dismissals[j].dismissal_id) {

                printf("[FAIL] Duplicate dismissal ID: %d\n",
                       database->dismissals[i].dismissal_id);

                return 0;
            }
        }
    }

    printf("[PASS] Dismissal IDs are unique.\n");


    /* Review IDs */

    for (int i = 0; i < database->review_count; i++) {

        for (int j = i + 1; j < database->review_count; j++) {

            if (database->reviews[i].review_id ==
                database->reviews[j].review_id) {

                printf("[FAIL] Duplicate review ID: %d\n",
                       database->reviews[i].review_id);

                return 0;
            }
        }
    }

    printf("[PASS] Review IDs are unique.\n");


    /* Replacement IDs */

    for (int i = 0; i < database->replacement_count; i++) {

        for (int j = i + 1; j < database->replacement_count; j++) {

            if (database->replacements[i].replacement_id ==
                database->replacements[j].replacement_id) {

                printf("[FAIL] Duplicate replacement ID: %d\n",
                       database->replacements[i].replacement_id);

                return 0;
            }
        }
    }

    printf("[PASS] Replacement IDs are unique.\n");

    return 1;
}


/* =========================================================
   SECTION 5: MATCH VALIDATION
   ========================================================= */

static int validateMatches(const struct Database *database)
{
    printf("\n========== MATCH VALIDATION ==========\n");

    for (int i = 0; i < database->match_count; i++) {

        const struct Match *match = &database->matches[i];

        if (!teamExists(database, match->team1_id)) {

            printf("[FAIL] Match %d has invalid Team 1 ID: %d\n",
                   match->match_id, match->team1_id);

            return 0;
        }

        if (!teamExists(database, match->team2_id)) {

            printf("[FAIL] Match %d has invalid Team 2 ID: %d\n",
                   match->match_id, match->team2_id);

            return 0;
        }

        if (match->team1_id == match->team2_id) {

            printf("[FAIL] Match %d has identical teams.\n",
                   match->match_id);

            return 0;
        }

        if (match->winner_id != 0 &&
            match->winner_id != match->team1_id &&
            match->winner_id != match->team2_id) {

            printf("[FAIL] Match %d has an invalid winner ID.\n",
                   match->match_id);

            return 0;
        }

        if (match->toss_winner_id != 0 &&
            match->toss_winner_id != match->team1_id &&
            match->toss_winner_id != match->team2_id) {

            printf("[FAIL] Match %d has an invalid toss winner.\n",
                   match->match_id);

            return 0;
        }

        if (match->player_of_match_id[0] != '\0' &&
            !playerExists(database, match->player_of_match_id)) {

            printf("[FAIL] Match %d has an invalid player of the match.\n",
                   match->match_id);

            return 0;
        }
    }

    printf("[PASS] All match records are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 6: MATCH PLAYER VALIDATION
   ========================================================= */

static int validateMatchPlayers(const struct Database *database)
{
    printf("\n========== MATCH PLAYER VALIDATION ==========\n");

    for (int i = 0; i < database->match_player_count; i++) {

        const struct MatchPlayer *record =
            &database->match_players[i];

        if (!matchExists(database, record->match_id)) {

            printf("[FAIL] Match-player record references invalid match %d.\n",
                   record->match_id);

            return 0;
        }

        if (!teamExists(database, record->team_id)) {

            printf("[FAIL] Match-player record references invalid team %d.\n",
                   record->team_id);

            return 0;
        }

        if (!playerExists(database, record->player_id)) {

            printf("[FAIL] Match-player record references invalid player %s.\n",
                   record->player_id);

            return 0;
        }

        const struct Match *match = NULL;

        for (int j = 0; j < database->match_count; j++) {

            if (database->matches[j].match_id == record->match_id) {
                match = &database->matches[j];
                break;
            }
        }

        if (match == NULL ||
            (record->team_id != match->team1_id &&
             record->team_id != match->team2_id)) {

            printf("[FAIL] Player %s is assigned to a team not participating "
                   "in match %d.\n",
                   record->player_id, record->match_id);

            return 0;
        }

        /* Prevent duplicate player assignments within a match. */

        for (int j = i + 1; j < database->match_player_count; j++) {

            if (database->match_players[j].match_id == record->match_id &&
                strcmp(database->match_players[j].player_id,
                       record->player_id) == 0) {

                printf("[FAIL] Duplicate player assignment in match %d: %s\n",
                       record->match_id, record->player_id);

                return 0;
            }
        }
    }

    printf("[PASS] All match-player relationships are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 7: INNINGS VALIDATION
   ========================================================= */

static int validateInnings(const struct Database *database)
{
    printf("\n========== INNINGS VALIDATION ==========\n");

    for (int i = 0; i < database->innings_count; i++) {

        const struct Innings *innings = &database->innings[i];

        if (!matchExists(database, innings->match_id)) {

            printf("[FAIL] Innings references invalid match %d.\n",
                   innings->match_id);

            return 0;
        }

        if (!teamExists(database, innings->batting_team_id) ||
            !teamExists(database, innings->bowling_team_id)) {

            printf("[FAIL] Innings references an invalid team.\n");

            return 0;
        }

        if (innings->batting_team_id == innings->bowling_team_id) {

            printf("[FAIL] Innings has identical batting and bowling teams.\n");

            return 0;
        }

        /* Both teams must belong to the match. */

        const struct Match *match = NULL;

        for (int j = 0; j < database->match_count; j++) {

            if (database->matches[j].match_id == innings->match_id) {
                match = &database->matches[j];
                break;
            }
        }

        if (match == NULL ||
            !((innings->batting_team_id == match->team1_id &&
               innings->bowling_team_id == match->team2_id) ||
              (innings->batting_team_id == match->team2_id &&
               innings->bowling_team_id == match->team1_id))) {

            printf("[FAIL] Innings has teams inconsistent with match %d.\n",
                   innings->match_id);

            return 0;
        }

        if (innings->innings_number <= 0) {

            printf("[FAIL] Invalid innings number in match %d.\n",
                   innings->match_id);

            return 0;
        }

        for (int j = i + 1; j < database->innings_count; j++) {

            if (database->innings[j].match_id == innings->match_id &&
                database->innings[j].innings_number ==
                    innings->innings_number) {

                printf("[FAIL] Duplicate innings number in match %d.\n",
                       innings->match_id);

                return 0;
            }
        }
    }

    printf("[PASS] All innings relationships are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 8: BALL EVENT VALIDATION
   ========================================================= */

static int validateEvents(const struct Database *database)
{
    printf("\n========== BALL EVENT VALIDATION ==========\n");

    for (int i = 0; i < database->event_count; i++) {

        const struct BallEvent *event = &database->events[i];

        if (!matchExists(database, event->match_id)) {

            printf("[FAIL] Event %d references invalid match %d.\n",
                   event->event_id, event->match_id);

            return 0;
        }

        const struct Innings *innings =
            findInnings(database, event->match_id,
                        event->innings_number);

        if (innings == NULL) {

            printf("[FAIL] Event %d references nonexistent innings.\n",
                   event->event_id);

            return 0;
        }

        if (!playerExists(database, event->batter_id) ||
            !playerExists(database, event->non_striker_id) ||
            !playerExists(database, event->bowler_id)) {

            printf("[FAIL] Event %d references an invalid player.\n",
                   event->event_id);

            return 0;
        }

        if (strcmp(event->batter_id, event->non_striker_id) == 0) {

            printf("[FAIL] Event %d has the same batter and non-striker.\n",
                   event->event_id);

            return 0;
        }

        if (!playerBelongsToTeamInMatch(
                database, event->match_id,
                innings->batting_team_id, event->batter_id)) {

            printf("[FAIL] Batter %s does not belong to the batting team "
                   "in match %d.\n",
                   event->batter_id, event->match_id);

            return 0;
        }

        if (!playerBelongsToTeamInMatch(
                database, event->match_id,
                innings->batting_team_id, event->non_striker_id)) {

            printf("[FAIL] Non-striker %s does not belong to the batting team "
                   "in match %d.\n",
                   event->non_striker_id, event->match_id);

            return 0;
        }

        if (!playerBelongsToTeamInMatch(
                database, event->match_id,
                innings->bowling_team_id, event->bowler_id)) {

            printf("[FAIL] Bowler %s does not belong to the bowling team "
                   "in match %d.\n",
                   event->bowler_id, event->match_id);

            return 0;
        }

        if (event->delivery_index <= 0) {

            printf("[FAIL] Event %d has an invalid delivery index.\n",
                   event->event_id);

            return 0;
        }

        if (event->batter_runs < 0 ||
            event->extras < 0 ||
            event->total_runs < 0) {

            printf("[FAIL] Event %d contains negative runs.\n",
                   event->event_id);

            return 0;
        }

        if (event->total_runs != event->batter_runs + event->extras) {

            printf("[FAIL] Event %d has inconsistent total runs.\n",
                   event->event_id);

            return 0;
        }

        if (event->is_legal_delivery != 0 &&
            event->is_legal_delivery != 1) {

            printf("[FAIL] Event %d has invalid legal-delivery flag.\n",
                   event->event_id);

            return 0;
        }
    }

    printf("[PASS] All ball-event relationships are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 9: DISMISSAL VALIDATION
   ========================================================= */

static int validateDismissals(const struct Database *database)
{
    printf("\n========== DISMISSAL VALIDATION ==========\n");

    for (int i = 0; i < database->dismissal_count; i++) {

        const struct Dismissal *dismissal =
            &database->dismissals[i];

        if (!eventExists(database, dismissal->event_id)) {

            printf("[FAIL] Dismissal %d references invalid event %d.\n",
                   dismissal->dismissal_id, dismissal->event_id);

            return 0;
        }

        if (!playerExists(database, dismissal->player_out_id)) {

            printf("[FAIL] Dismissal %d references invalid dismissed player.\n",
                   dismissal->dismissal_id);

            return 0;
        }

        const struct BallEvent *event = NULL;

        for (int j = 0; j < database->event_count; j++) {

            if (database->events[j].event_id == dismissal->event_id) {
                event = &database->events[j];
                break;
            }
        }

        if (event == NULL ||
            (strcmp(event->batter_id, dismissal->player_out_id) != 0 &&
             strcmp(event->non_striker_id, dismissal->player_out_id) != 0)) {

            printf("[FAIL] Dismissed player does not match event %d.\n",
                   dismissal->event_id);

            return 0;
        }
    }

    printf("[PASS] All dismissal relationships are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 10: DISMISSAL FIELDER VALIDATION
   ========================================================= */

static int validateDismissalFielders(
    const struct Database *database)
{
    printf("\n========== DISMISSAL FIELDER VALIDATION ==========\n");

    for (int i = 0; i < database->dismissal_fielder_count; i++) {

        const struct DismissalFielder *fielder =
            &database->dismissal_fielders[i];

        if (!dismissalExists(database, fielder->dismissal_id)) {

            printf("[FAIL] Fielder record references invalid dismissal %d.\n",
                   fielder->dismissal_id);

            return 0;
        }

        if (!playerExists(database, fielder->player_id)) {

            printf("[FAIL] Dismissal fielder references invalid player %s.\n",
                   fielder->player_id);

            return 0;
        }

        if (fielder->is_substitute != 0 &&
            fielder->is_substitute != 1) {

            printf("[FAIL] Invalid substitute flag for player %s.\n",
                   fielder->player_id);

            return 0;
        }
                /* Prevent duplicate player entries for the same dismissal. */
        for (int j = 0; j < i; j++) {

            const struct DismissalFielder *previous =
                &database->dismissal_fielders[j];

            if (previous->dismissal_id == fielder->dismissal_id &&
                strcmp(previous->player_id, fielder->player_id) == 0) {

                printf("[FAIL] Duplicate fielder %s for dismissal %d.\n",
                       fielder->player_id,
                       fielder->dismissal_id);

                return 0;
            }
        }
    }

    printf("[PASS] All dismissal-fielder relationships are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 11: REVIEW VALIDATION
   ========================================================= */

static int validateReviews(const struct Database *database)
{
    printf("\n========== REVIEW VALIDATION ==========\n");

    for (int i = 0; i < database->review_count; i++) {

        const struct Review *review = &database->reviews[i];

        if (!matchExists(database, review->match_id)) {

            printf("[FAIL] Review %d references invalid match %d.\n",
                   review->review_id, review->match_id);

            return 0;
        }

        if (findInnings(database, review->match_id,
                        review->innings_number) == NULL) {

            printf("[FAIL] Review %d references invalid innings.\n",
                   review->review_id);

            return 0;
        }

        if (!eventDeliveryExists(
                database, review->match_id,
                review->innings_number, review->delivery_index)) {

            printf("[FAIL] Review %d references nonexistent delivery.\n",
                   review->review_id);

            return 0;
        }
    }

    printf("[PASS] All review relationships are valid.\n");

    return 1;
}


/* =========================================================
   SECTION 12: REPLACEMENT VALIDATION
   ========================================================= */

static int validateReplacements(const struct Database *database)
{
    printf("\n========== REPLACEMENT VALIDATION ==========\n");

    for (int i = 0; i < database->replacement_count; i++) {

        const struct Replacement *replacement =
            &database->replacements[i];

        if (!matchExists(database, replacement->match_id)) {

            printf("[FAIL] Replacement %d references invalid match.\n",
                   replacement->replacement_id);

            return 0;
        }

        if (findInnings(database, replacement->match_id,
                        replacement->innings_number) == NULL) {

            printf("[FAIL] Replacement %d references invalid innings.\n",
                   replacement->replacement_id);

            return 0;
        }

        if (!playerExists(database, replacement->player_in_id) ||
            !playerExists(database, replacement->player_out_id)) {

            printf("[FAIL] Replacement %d references invalid player.\n",
                   replacement->replacement_id);

            return 0;
        }

        if (strcmp(replacement->player_in_id,
                   replacement->player_out_id) == 0) {

            printf("[FAIL] Replacement %d has identical incoming and "
                   "outgoing players.\n",
                   replacement->replacement_id);

            return 0;
        }
    }

    printf("[PASS] All replacement relationships are valid.\n");

    return 1;
}
/* =========================================================
   SECTION 13: PLAYER ROLE VALIDATION
   ========================================================= */

static int validatePlayerRoles(const struct Database *database)
{
    printf("\n========== PLAYER ROLE VALIDATION ==========\n");

    for (int i = 0; i < database->player_count; i++) {

        const char *role = database->players[i].role;

        if (strcmp(role, "Batter") != 0 &&
            strcmp(role, "Bowler") != 0 &&
            strcmp(role, "All-rounder") != 0 &&
            strcmp(role, "Wicketkeeper") != 0 &&
            strcmp(role, "Not recorded") != 0) {

            printf(
                "[FAIL] Invalid role for player: %s (ID: %s)\n",
                database->players[i].name,
                database->players[i].player_id
            );

            return 0;
        }
    }

    printf("[PASS] All player roles are valid.\n");

    return 1;
}

/* =========================================================
   SECTION 13: PUBLIC DATABASE VALIDATION FUNCTION
   ========================================================= */

int validateDatabase(const struct Database *database)
{
    if (database == NULL) {

        printf("[FAIL] Database pointer is NULL.\n");

        return 0;
    }

    printf("\n");
    printf("============================================\n");
    printf("       HISTORICAL DATABASE VALIDATION      \n");
    printf("============================================\n");

    if (!validateDatabaseCounts(database))
        return 0;

    if (!validatePlayerRoles(database))
        return 0;

    if (!validateUniqueIDs(database))
        return 0;

    if (!validateMatches(database))
        return 0;

    if (!validateMatchPlayers(database))
        return 0;

    if (!validateInnings(database))
        return 0;

    if (!validateEvents(database))
        return 0;

    if (!validateDismissals(database))
        return 0;

    if (!validateDismissalFielders(database))
        return 0;

    if (!validateReviews(database))
        return 0;

    if (!validateReplacements(database))
        return 0;

    printf("\n");
    printf("============================================\n");
    printf(" [SUCCESS] DATABASE VALIDATION PASSED      \n");
    printf("============================================\n");

    return 1;
}
