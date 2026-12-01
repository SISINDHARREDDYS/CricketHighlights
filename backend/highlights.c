#include "highlights.h"
#include <stdio.h>
#include <string.h>


/* Initialize one highlight record. */
void initializeHighlight(struct Highlight *highlight){
    if(highlight == NULL){
        return;
    }
    memset(highlight, 0, sizeof(struct Highlight));
}

/* Convert highlight type into readable text. */
const char *highlightTypeToString(enum HighlightType type){
    switch(type){
        case BOUNDARY:
            return "Boundary";
        case WICKET_HIGHLIGHT:
            return "Wicket";
        case MILESTONE:
            return "Milestone";
        case HAT_TRICK:
            return "Hat-trick";
        case MAIDEN_OVER:
            return "Maiden Over";
        case EXPENSIVE_OVER:
            return "Expensive Over";
        case PARTNERSHIP:
            return "Partnership";
        case MATCH_RESULT:
            return "Match Result";
        default:
            return "Unknown";
    }
}
/*
 * Find a player using their player ID.
 * Returns the player's name if found.
 */
static const char *getPlayerName(const struct Database *database,const char *player_id){
    if(database == NULL || player_id == NULL){
        return "Unknown Player";
    }
    int index = findPlayerById(database->players,database->player_count,player_id);
    if(index == -1){
        return "Unknown Player";
    }
    return database->players[index].name;
}
/*
 * Find a delivery using its event ID.
 * Returns the event array index, or -1 if not found.
 */
static int findEventIndex(const struct Database *database,int event_id){
    if(database == NULL) {
        return -1;
    }
    for(int i = 0; i < database->event_count; i++) {
        if(database->events[i].event_id == event_id) {
            return i;
        }
    }
    return -1;
}
/*
 * Convert dismissal types into natural cricket descriptions.
 */
static const char *getDismissalDescription(const char *type)
{
    if (type == NULL) {
        return "was dismissed";
    }

    if (strcmp(type, "caught") == 0) {
        return "was caught";
    }

    if (strcmp(type, "bowled") == 0) {
        return "was bowled";
    }

    if (strcmp(type, "caught and bowled") == 0) {
        return "was caught and bowled";
    }

    if (strcmp(type, "lbw") == 0) {
        return "was trapped lbw";
    }

    if (strcmp(type, "run out") == 0) {
        return "was run out";
    }

    if (strcmp(type, "stumped") == 0) {
        return "was stumped";
    }

    if (strcmp(type, "hit wicket") == 0) {
        return "was dismissed hit wicket";
    }

    if (strcmp(type, "retired hurt") == 0) {
        return "retired hurt";
    }

    if (strcmp(type, "retired out") == 0) {
        return "was retired out";
    }

    if (strcmp(type, "obstructing the field") == 0) {
        return "was dismissed for obstructing the field";
    }

    return "was dismissed";
}


/*
 * Add one highlight to the output array.
 *
 * Returns:
 *  0  Success
 * -1  Invalid input or insufficient capacity
 */
static int addHighlight(struct Highlight highlights[],int capacity,int *highlight_count,int match_id,int innings_number,int event_id,const char *player_id,enum HighlightType type,const char *description){
    if(highlights == NULL ||highlight_count == NULL ||player_id == NULL ||description == NULL || capacity <= 0 ||*highlight_count < 0 ||*highlight_count >= capacity){
        return -1;
    }
    struct Highlight *highlight =&highlights[*highlight_count];
    initializeHighlight(highlight);
    highlight->highlight_id = *highlight_count + 1;
    highlight->match_id = match_id;
    highlight->innings_number = innings_number;
    highlight->event_id = event_id;
    snprintf(highlight->player_id,sizeof(highlight->player_id),"%s",player_id);
    highlight->type = type;
    snprintf(highlight->description,sizeof(highlight->description),"%s",description);
    (*highlight_count)++;
    return 0;
}
/*
 * Generate boundary highlights.
 *
 * A boundary is provisionally identified when batter_runs
 * equals 4 or 6.
 */
static int generateBoundaryHighlights(const struct Database *database,int match_id,struct Highlight highlights[],int capacity,int *highlight_count){
    for(int i = 0; i < database->event_count; i++){
        const struct BallEvent *event = &database->events[i];
        if(event->match_id != match_id){
            continue;
        }
        if(event->batter_runs != 4 && event->batter_runs != 6){
            continue;
        }
        const char *player_name = getPlayerName(database, event->batter_id);
        char description[HIGHLIGHT_DESCRIPTION_LENGTH];
        snprintf(description,sizeof(description),"%s scored a %s in innings %d.",player_name,event->batter_runs == 4 ? "FOUR" : "SIX",event->innings_number);
        if(addHighlight(highlights,capacity,highlight_count,match_id,event->innings_number,event->event_id,event->batter_id,BOUNDARY,description) != 0){
            return -1;
        }
    }
    return 0;
}
/*
 * Generate wicket highlights.
 *
 * Each dismissal is linked to its delivery using event_id.
 * Run-outs are included because they are wickets, even though
 * they are not credited to the bowler.
 */
/*
 * Generate wicket highlights for a match.
 */
static int generateWicketHighlights(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[],
    int capacity,
    int *highlight_count
)
{
    for (int i = 0; i < database->dismissal_count; i++) {

        const struct Dismissal *dismissal =
            &database->dismissals[i];

        int event_index = findEventIndex(
            database,
            dismissal->event_id
        );

        if (event_index == -1) {
            continue;
        }

        const struct BallEvent *event =
            &database->events[event_index];

        if (event->match_id != match_id) {
            continue;
        }

        const char *player_name = getPlayerName(
            database,
            dismissal->player_out_id
        );

        const char *dismissal_description =
            getDismissalDescription(
                dismissal->dismissal_type
            );

        char description[HIGHLIGHT_DESCRIPTION_LENGTH];

        snprintf(
            description,
            sizeof(description),
            "%s %s in innings %d.",
            player_name,
            dismissal_description,
            event->innings_number
        );

        if (addHighlight(
                highlights,
                capacity,
                highlight_count,
                match_id,
                event->innings_number,
                event->event_id,
                dismissal->player_out_id,
                WICKET_HIGHLIGHT,
                description
            ) != 0) {

            return -1;
        }
    }

    return 0;
}
/*
 * Check whether a dismissal is credited to the bowler.
 */
static int isBowlerCreditedWicket(const char *dismissal_type){
    if(dismissal_type == NULL){
        return 0;
    }
    return (
        strcmp(dismissal_type, "bowled") == 0 ||
        strcmp(dismissal_type, "caught") == 0 ||
        strcmp(dismissal_type, "caught and bowled") == 0 ||
        strcmp(dismissal_type, "lbw") == 0 ||
        strcmp(dismissal_type, "stumped") == 0);
}
/*
 * Generate hat-trick highlights for a match.
 *
 * Each bowler has an independent consecutive-wicket streak.
 * A delivery without a bowler-credited wicket resets that
 * bowler's streak.
 */
static int generateHatTrickHighlights(const struct Database *database,int match_id,struct Highlight highlights[],int capacity,int *highlight_count){
    if(database == NULL || highlights == NULL || highlight_count == NULL || match_id <= 0 || capacity <= 0){
        return -1;
    }
    /*
     * Process each innings independently.
     */
    for(int inning_index = 0;inning_index < database->innings_count;inning_index++) {
        const struct Innings *innings = &database->innings[inning_index];
        if(innings->match_id != match_id){
            continue;
        }
        int bowler_streak[MAX_PLAYERS] = {0};
        int hat_trick_generated[MAX_PLAYERS] = {0};
        /*
         * Events are processed in their stored chronological
         * order within this innings.
         */
        for(int i = 0; i < database->event_count; i++){
            const struct BallEvent *event = &database->events[i];
            if(event->match_id != match_id || event->innings_number != innings->innings_number){
                continue;
            }
            /*
             * Find the bowler's player-array index.
             */
            int bowler_index = findPlayerById(database->players,database->player_count,event->bowler_id);
            if(bowler_index < 0 || bowler_index >= MAX_PLAYERS) {
                return -1;
            }
            /*
             * Check whether this delivery contains a
             * bowler-credited dismissal.
             *
             * Multiple dismissal records on one event
             * still count as only one wicket delivery.
             */
            int credited_wicket = 0;
            for(int j = 0;j < database->dismissal_count;j++) {
                const struct Dismissal *dismissal = &database->dismissals[j];
                if(dismissal->event_id != event->event_id){
                    continue;
                }
                if(isBowlerCreditedWicket(dismissal->dismissal_type)){
                    credited_wicket = 1;
                    break;
                }
            }
            /*
             * Update this bowler's streak.
             */
            if(credited_wicket){
                bowler_streak[bowler_index]++;
            }
            else{
                bowler_streak[bowler_index] = 0;
                hat_trick_generated[bowler_index] = 0;
            }
            /*
             * Generate exactly one highlight when the
             * streak first reaches three.
             */
            if(bowler_streak[bowler_index] == 3 && !hat_trick_generated[bowler_index]) {
                const char *bowler_name = getPlayerName(database,event->bowler_id);
                char description[HIGHLIGHT_DESCRIPTION_LENGTH];
                snprintf(description,sizeof(description),"%s takes a hat-trick!",bowler_name);
                if(addHighlight(highlights,capacity,highlight_count,match_id,innings->innings_number,event->event_id,event->bowler_id,HAT_TRICK,description) != 0){
                    return -1;
                }
                hat_trick_generated[bowler_index] = 1;
            }
        }
    }
    return 0;
}
/*
 * Generate batting milestone highlights.
 *
 * Supported milestones:
 * 50 runs  - Half-century
 * 100 runs - Century
 * 200 runs - Double century
 *
 * Each batter's running score is maintained separately.
 */
static int generateMilestoneHighlights(const struct Database *database,int match_id,struct Highlight highlights[],int capacity,int *highlight_count){
    int player_runs[MAX_PLAYERS] = {0};
    int current_innings = 0;
    const int milestones[] = {50, 100, 200};
    for(int i = 0; i < database->event_count; i++){
        const struct BallEvent *event = &database->events[i];
        if(event->match_id != match_id){
            continue;
        }
        /*
        * Reset all running scores when the innings changes.
        */
        if(event->innings_number <= 0){
          return -1;
        }
        if(event->innings_number != current_innings){
          memset(player_runs, 0, sizeof(player_runs));
          current_innings = event->innings_number;
        }
        /*
         * Find the batter's database index.
         */
        int player_index = findPlayerById(database->players,database->player_count,event->batter_id);
        if(player_index < 0 || player_index >= MAX_PLAYERS) {
            return -1;
        }
        /*
         * Store the score before and after this delivery.
         */
        int previous_runs = player_runs[player_index];
        player_runs[player_index] += event->batter_runs;
        int current_runs = player_runs[player_index];
        /*
         * Check whether this delivery crossed a milestone.
         */
        for(int j = 0;j < (int)(sizeof(milestones) / sizeof(milestones[0]));j++){
            int milestone = milestones[j];
            if (previous_runs < milestone && current_runs >= milestone) {
                const char *player_name = getPlayerName(database, event->batter_id);
                char description[HIGHLIGHT_DESCRIPTION_LENGTH];
                const char *milestone_name;
                if (milestone == 50) {
                  milestone_name = "half-century";
                }
                else if (milestone == 100) {
                    milestone_name = "century";
                }
                else {
                    milestone_name = "double century";
                }
                snprintf(description,sizeof(description),"%s scored a %s (%d runs) in innings %d.",player_name,milestone_name,milestone,event->innings_number);
                if (addHighlight(highlights,capacity,highlight_count,match_id,event->innings_number,event->event_id,event->batter_id,MILESTONE,description) != 0) {
                    return -1;
                }
            }
        }
    }
    return 0;
}
/*
 * Generate all currently implemented highlights for one match.
 *
 * Returns:
 *  >= 0  Number of highlights generated
 *   -1   Error
 */
 /*
 * Add a maiden-over highlight if the completed over qualifies.
 */
static int addMaidenOverIfApplicable(const struct Database *database,struct Highlight highlights[],int capacity,int *highlight_count,int match_id,int innings_number,int over_number,int balls_per_over,int legal_balls,int bowler_runs,int bowler_consistent,int last_event_id,const char *bowler_id){
    if (legal_balls != balls_per_over || bowler_runs != 0 || !bowler_consistent) {
        return 0;
    }
    const char *bowler_name = getPlayerName(database, bowler_id);
    char description[HIGHLIGHT_DESCRIPTION_LENGTH];
    snprintf(description,sizeof(description),"%s bowled a maiden over (Over %d, Innings %d).",bowler_name,over_number,innings_number);
    return addHighlight(highlights,capacity,highlight_count,match_id,innings_number,last_event_id,bowler_id,MAIDEN_OVER,description);
}
/*
 * Generate maiden-over highlights for one match.
 * A maiden over must:
 * - Be completed.
 * - Contain exactly balls_per_over legal deliveries.
 * - Have zero runs conceded by the bowler.
 * - Have the same bowler throughout the over.
 * Returns:
 *   0  Success
 *  -1  Error
 */
static int generateMaidenOverHighlights(const struct Database *database,int match_id,struct Highlight highlights[],int capacity,int *highlight_count){
    if(database == NULL ||highlights == NULL ||highlight_count == NULL ||capacity <= 0 ||match_id <= 0){
        return -1;
    }
    int match_index = findMatchById(database->matches,database->match_count,match_id);
    if (match_index == -1) {
        return -1;
    }
    int balls_per_over = database->matches[match_index].balls_per_over;
    if(balls_per_over <= 0) {
        return -1;
    }
    /* Process each innings independently. */
    for(int i = 0; i < database->innings_count; i++){
        const struct Innings *innings = &database->innings[i];
        if(innings->match_id != match_id) {
            continue;
        }
        int current_over = -1;
        int legal_balls = 0;
        int bowler_runs = 0;
        int last_event_id = 0;
        int bowler_consistent = 1;
        int over_active = 0;
        char current_bowler_id[PLAYER_ID_LENGTH] = "";
        /* Process deliveries belonging to this innings. */
        for (int j = 0; j < database->event_count; j++) {
            const struct BallEvent *event = &database->events[j];
            if (event->match_id != match_id || event->innings_number != innings->innings_number) {
                continue;
            }
            if (event->over_number <= 0 || (event->is_legal_delivery != 0 && event->is_legal_delivery != 1)) {
                return -1;
            }
            /*
             * Start a new over when necessary.
             */
            if (!over_active || event->over_number != current_over) {
                /*
                 * Finish the previous over before starting
                 * the next one.
                 */
                if(over_active) {
                    if (addMaidenOverIfApplicable(database,highlights,capacity,highlight_count,match_id,innings->innings_number,current_over,balls_per_over,legal_balls,bowler_runs,bowler_consistent,last_event_id,current_bowler_id) != 0) {
                        return -1;
                    }
                }
                /* Initialize the new over. */
                current_over = event->over_number;
                legal_balls = 0;
                bowler_runs = 0;
                last_event_id = 0;
                bowler_consistent = 1;
                over_active = 1;
                snprintf(current_bowler_id,sizeof(current_bowler_id),"%s",event->bowler_id);
            }
            /*
             * A bowler change within an over makes the
             * over invalid for maiden classification.
             */
            if(strcmp(current_bowler_id,event->bowler_id) != 0) {
                bowler_consistent = 0;
            }
            /* Count only legal deliveries. */
            if (event->is_legal_delivery == 1) {
                legal_balls++;
            }
            /*
             * Calculate runs conceded by the bowler.
             * Byes and leg-byes are deliberately excluded.
             */
            bowler_runs += event->batter_runs + event->wide_runs + event->noball_runs;
            last_event_id = event->event_id;
        }
        /*
         * Finish the final over of this innings.
         */
        if(over_active) {
            if (addMaidenOverIfApplicable(database,highlights,capacity,highlight_count,match_id,innings->innings_number,current_over,balls_per_over,legal_balls,bowler_runs,bowler_consistent,last_event_id,current_bowler_id) != 0) {
                return -1;
            }
        }
    }
    return 0;
}
/*
 * Add an expensive-over highlight if the completed over
 * satisfies the required conditions.
 */
static int addExpensiveOverIfApplicable(
    const struct Database *database,
    struct Highlight highlights[],
    int capacity,
    int *highlight_count,
    int match_id,
    int innings_number,
    int over_number,
    int balls_per_over,
    int legal_balls,
    int bowler_runs,
    int bowler_consistent,
    int last_event_id,
    const char *bowler_id
)
{
    if (legal_balls != balls_per_over ||
        bowler_runs < EXPENSIVE_OVER_RUNS ||
        !bowler_consistent) {

        return 0;
    }

    const char *bowler_name =
        getPlayerName(database, bowler_id);

    char description[HIGHLIGHT_DESCRIPTION_LENGTH];

    snprintf(
        description,
        sizeof(description),
        "%s conceded %d runs in Over %d (Innings %d).",
        bowler_name,
        bowler_runs,
        over_number,
        innings_number
    );

    return addHighlight(
        highlights,
        capacity,
        highlight_count,
        match_id,
        innings_number,
        last_event_id,
        bowler_id,
        EXPENSIVE_OVER,
        description
    );
}


/*
 * Generate expensive-over highlights for one match.
 *
 * An expensive over must:
 * - Be completed.
 * - Contain exactly balls_per_over legal deliveries.
 * - Have at least EXPENSIVE_OVER_RUNS conceded by the bowler.
 * - Have the same bowler throughout the over.
 *
 * Returns:
 *   0  Success
 *  -1  Error
 */
static int generateExpensiveOverHighlights(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[],
    int capacity,
    int *highlight_count
)
{
    if (database == NULL ||
        highlights == NULL ||
        highlight_count == NULL ||
        capacity <= 0 ||
        match_id <= 0) {

        return -1;
    }

    int match_index = findMatchById(
        database->matches,
        database->match_count,
        match_id
    );

    if (match_index == -1) {
        return -1;
    }

    int balls_per_over =
        database->matches[match_index].balls_per_over;

    if (balls_per_over <= 0) {
        return -1;
    }

    /* Process each innings independently. */
    for (int i = 0; i < database->innings_count; i++) {

        const struct Innings *innings =
            &database->innings[i];

        if (innings->match_id != match_id) {
            continue;
        }

        int current_over = -1;
        int legal_balls = 0;
        int bowler_runs = 0;
        int last_event_id = 0;
        int bowler_consistent = 1;
        int over_active = 0;

        char current_bowler_id[PLAYER_ID_LENGTH] = "";

        /* Process deliveries belonging to this innings. */
        for (int j = 0; j < database->event_count; j++) {

            const struct BallEvent *event =
                &database->events[j];

            if (event->match_id != match_id ||
                event->innings_number != innings->innings_number) {

                continue;
            }

            if (event->over_number <= 0 ||
                (event->is_legal_delivery != 0 &&
                 event->is_legal_delivery != 1)) {

                return -1;
            }

            /* Detect the beginning of a new over. */
            if (!over_active ||
                event->over_number != current_over) {

                /* Finish the previous over. */
                if (over_active) {

                    if (addExpensiveOverIfApplicable(
                            database,
                            highlights,
                            capacity,
                            highlight_count,
                            match_id,
                            innings->innings_number,
                            current_over,
                            balls_per_over,
                            legal_balls,
                            bowler_runs,
                            bowler_consistent,
                            last_event_id,
                            current_bowler_id
                        ) != 0) {

                        return -1;
                    }
                }

                /* Initialize the new over. */
                current_over = event->over_number;
                legal_balls = 0;
                bowler_runs = 0;
                last_event_id = 0;
                bowler_consistent = 1;
                over_active = 1;

                snprintf(
                    current_bowler_id,
                    sizeof(current_bowler_id),
                    "%s",
                    event->bowler_id
                );
            }

            /* Verify that the same bowler delivered the over. */
            if (strcmp(
                    current_bowler_id,
                    event->bowler_id
                ) != 0) {

                bowler_consistent = 0;
            }

            /* Count legal deliveries only. */
            if (event->is_legal_delivery == 1) {
                legal_balls++;
            }

            /*
             * Runs conceded by the bowler:
             * batter runs + wides + no-balls.
             *
             * Byes and leg-byes are excluded.
             */
            bowler_runs +=
                event->batter_runs +
                event->wide_runs +
                event->noball_runs;

            last_event_id = event->event_id;
        }

        /* Finish the final over of this innings. */
        if (over_active) {

            if (addExpensiveOverIfApplicable(
                    database,
                    highlights,
                    capacity,
                    highlight_count,
                    match_id,
                    innings->innings_number,
                    current_over,
                    balls_per_over,
                    legal_balls,
                    bowler_runs,
                    bowler_consistent,
                    last_event_id,
                    current_bowler_id
                ) != 0) {

                return -1;
            }
        }
    }

    return 0;
}
/*
 * Generate partnership milestone highlights.
 *
 * Partnership runs include:
 * - Batter runs
 * - Wides
 * - No-balls
 * - Byes
 * - Leg-byes
 * - Other extras
 *
 * Runs scored on a wicket delivery are included in the
 * partnership that ends on that delivery.
 *
 * A new partnership begins after the wicket delivery.
 */
static int generatePartnershipHighlights(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[],
    int capacity,
    int *highlight_count
)
{
    if (database == NULL ||
        highlights == NULL ||
        highlight_count == NULL ||
        capacity <= 0 ||
        match_id <= 0 ||
        PARTNERSHIP_MILESTONE_RUNS <= 0) {

        return -1;
    }

    /* Process each innings independently. */
    for (int i = 0; i < database->innings_count; i++) {

        const struct Innings *innings =
            &database->innings[i];

        if (innings->match_id != match_id) {
            continue;
        }

        int partnership_runs = 0;

        int next_milestone =
            PARTNERSHIP_MILESTONE_RUNS;

        /* Process deliveries in chronological order. */
        for (int j = 0; j < database->event_count; j++) {

            const struct BallEvent *event =
                &database->events[j];

            if (event->match_id != match_id ||
                event->innings_number != innings->innings_number) {

                continue;
            }

            int previous_runs = partnership_runs;

            /*
             * Add total delivery runs.
             * total_runs includes batter runs and extras.
             */
            partnership_runs += event->total_runs;

            /*
             * Generate every milestone crossed by this delivery.
             */
            while (previous_runs < next_milestone &&
                   partnership_runs >= next_milestone) {

                const char *batter_name =
                    getPlayerName(database, event->batter_id);

                const char *non_striker_name =
                    getPlayerName(database, event->non_striker_id);

                char description[HIGHLIGHT_DESCRIPTION_LENGTH];

                snprintf(
                    description,
                    sizeof(description),
                    "%s and %s reached a %d-run partnership in innings %d.",
                    batter_name,
                    non_striker_name,
                    next_milestone,
                    innings->innings_number
                );

                if (addHighlight(
                        highlights,
                        capacity,
                        highlight_count,
                        match_id,
                        innings->innings_number,
                        event->event_id,
                        event->batter_id,
                        PARTNERSHIP,
                        description
                    ) != 0) {

                    return -1;
                }

                next_milestone += PARTNERSHIP_MILESTONE_RUNS;
            }

            /*
             * Check whether this delivery contains a dismissal.
             */
            int wicket_fell = 0;

            for (int k = 0;
                 k < database->dismissal_count;
                 k++) {

                if (database->dismissals[k].event_id ==
                    event->event_id) {

                    wicket_fell = 1;
                    break;
                }
            }

            /*
             * The wicket delivery's runs have already been
             * included. Now reset for the next partnership.
             */
            if (wicket_fell) {

                partnership_runs = 0;

                next_milestone =
                    PARTNERSHIP_MILESTONE_RUNS;
            }
        }
    }

    return 0;
}
/*
 * Generate one match-result highlight.
 *
 * Match-level highlights use:
 * innings_number = 0
 * event_id = 0
 *
 * The Player of the Match is stored in player_id.
 */
static int generateMatchResultHighlight(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[],
    int capacity,
    int *highlight_count
)
{
    if (database == NULL ||
        highlights == NULL ||
        highlight_count == NULL ||
        capacity <= 0 ||
        match_id <= 0) {

        return -1;
    }

    int match_index = findMatchById(
        database->matches,
        database->match_count,
        match_id
    );

    if (match_index == -1) {
        return -1;
    }

    const struct Match *match =
        &database->matches[match_index];

    char description[HIGHLIGHT_DESCRIPTION_LENGTH];

    /* Identify the match result. */
    if (strcmp(match->result_type, "WIN") == 0) {

        int winner_index = findTeamById(
            database->teams,
            database->team_count,
            match->winner_id
        );

        if (winner_index == -1) {
            return -1;
        }

        snprintf(
            description,
            sizeof(description),
            "%s won the match.",
            database->teams[winner_index].team_name
        );
    }
    else if (strcmp(match->result_type, "TIE") == 0) {

        snprintf(
            description,
            sizeof(description),
            "The match ended in a tie."
        );
    }
    else if (strcmp(match->result_type, "NO_RESULT") == 0 ||
             strcmp(match->result_type, "NO RESULT") == 0) {

        snprintf(
            description,
            sizeof(description),
            "The match ended with no result."
        );
    }
    else {
        return -1;
    }

    /* Append Player of the Match when the ID is available. */
    const char *player_id = "";

    if (match->player_of_match_id[0] != '\0') {

        int player_index = findPlayerById(
            database->players,
            database->player_count,
            match->player_of_match_id
        );

        if (player_index != -1) {

            size_t used = strlen(description);

            snprintf(
                description + used,
                sizeof(description) - used,
                " Player of the Match: %s.",
                database->players[player_index].name
            );

            player_id = match->player_of_match_id;
        }
    }

    return addHighlight(
        highlights,
        capacity,
        highlight_count,
        match_id,
        0,
        0,
        player_id,
        MATCH_RESULT,
        description
    );
}

/*
 * Compare two highlights by their actual delivery positions.
 *
 * Match-result highlights always appear last.
 */
static int compareHighlightsChronologically(
    const struct Database *database,
    const struct Highlight *first,
    const struct Highlight *second
)
{
    if (first->type == MATCH_RESULT &&
        second->type != MATCH_RESULT) {
        return 1;
    }

    if (second->type == MATCH_RESULT &&
        first->type != MATCH_RESULT) {
        return -1;
    }

    if (first->type == MATCH_RESULT &&
        second->type == MATCH_RESULT) {
        return 0;
    }

    if (first->innings_number != second->innings_number) {
        return first->innings_number < second->innings_number
            ? -1 : 1;
    }

    int first_index = findEventIndex(
        database,
        first->event_id
    );

    int second_index = findEventIndex(
        database,
        second->event_id
    );

    if (first_index == -1 || second_index == -1) {

        if (first->event_id == second->event_id) {
            return 0;
        }

        return first->event_id < second->event_id
            ? -1 : 1;
    }

    int first_delivery =
        database->events[first_index].delivery_index;

    int second_delivery =
        database->events[second_index].delivery_index;

    if (first_delivery < second_delivery) {
        return -1;
    }

    if (first_delivery > second_delivery) {
        return 1;
    }

    /* Preserve original order for the same delivery. */
    return 0;
}

/*
 * Stable insertion sort for chronological highlights.
 */
static void sortHighlightsChronologically(
    const struct Database *database,
    struct Highlight highlights[],
    int count
)
{
    for (int i = 1; i < count; i++) {

        struct Highlight current = highlights[i];

        int j = i - 1;

        while (j >= 0 &&
               compareHighlightsChronologically(
                   database,
                   &current,
                   &highlights[j]
               ) < 0) {

            highlights[j + 1] = highlights[j];

            j--;
        }

        highlights[j + 1] = current;
    }
}

int generateAllHighlights(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[],
    int capacity
)
{
    if (database == NULL ||
        highlights == NULL ||
        capacity <= 0 ||
        match_id <= 0) {

        return -1;
    }

    if (findMatchById(
            database->matches,
            database->match_count,
            match_id
        ) == -1) {

        return -1;
    }

    int highlight_count = 0;

    /* Generate boundary highlights. */
    if (generateBoundaryHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }

    /* Generate wicket highlights. */
    if (generateWicketHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }

    /* Generate milestone highlights. */
    if (generateMilestoneHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }

    /* Generate hat-trick highlights. */
    if (generateHatTrickHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }

    /* Generate maiden-over highlights. */
    if (generateMaidenOverHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }

    /* Generate expensive-over highlights. */
    if (generateExpensiveOverHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }
        /* Generate partnership highlights. */
    if (generatePartnershipHighlights(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }
        /* Generate match-result highlight. */
    if (generateMatchResultHighlight(
            database,
            match_id,
            highlights,
            capacity,
            &highlight_count
        ) != 0) {

        return -1;
    }

    /* Arrange highlights in chronological match order. */
  /* Arrange highlights in chronological match order. */
  sortHighlightsChronologically(
    database,
    highlights,
    highlight_count
  );

  /* Reassign highlight IDs after chronological sorting. */
  for (int i = 0; i < highlight_count; i++) {
      highlights[i].highlight_id = i + 1;
  }

  return highlight_count;
}
/* Display one highlight. */
void displayHighlight(const struct Highlight *highlight)
{
    if (highlight == NULL) {
        return;
    }

    printf("\n----------------------------------------\n");

    printf("Highlight ID : %d\n", highlight->highlight_id);
    printf("Match ID     : %d\n", highlight->match_id);
    printf("Innings      : %d\n", highlight->innings_number);
    printf("Event ID     : %d\n", highlight->event_id);

    printf(
        "Player ID    : %s\n",
        highlight->player_id
    );

    printf(
        "Type         : %s\n",
        highlightTypeToString(highlight->type)
    );

    printf(
        "Description  : %s\n",
        highlight->description
    );

    printf("----------------------------------------\n");
}


/* Display all generated highlights. */
void displayAllHighlights(
    const struct Highlight highlights[],
    int count
)
{
    if (highlights == NULL || count <= 0) {
        printf("\nNo highlights available.\n");
        return;
    }

    printf("\n========== MATCH HIGHLIGHTS ==========\n");

    for (int i = 0; i < count; i++) {
        displayHighlight(&highlights[i]);
    }

    printf("\nTotal Highlights: %d\n", count);
}
