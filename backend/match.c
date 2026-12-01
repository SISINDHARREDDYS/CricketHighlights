#include "match.h"

#include <stdio.h>
#include <string.h>

void initializeMatch(struct Match *match)
{
    if (match == NULL) {
        return;
    }

    match->match_id = 0;

    match->date[0] = '\0';

    match->team1_id = 0;
    match->team2_id = 0;

    match->team1_name[0] = '\0';
    match->team2_name[0] = '\0';

    match->venue[0] = '\0';
    match->city[0] = '\0';

    match->overs = 0;
    match->balls_per_over = 0;

    match->toss_winner_id = 0;
    match->toss_decision[0] = '\0';

    match->winner_id = 0;
    match->result_type[0] = '\0';

    match->player_of_match_id[0] = '\0';

    match->event_name[0] = '\0';
    match->season[0] = '\0';
}

int findMatchById(
    const struct Match matches[],
    int match_count,
    int match_id
)
{
    if (matches == NULL || match_count <= 0 || match_id <= 0) {
        return -1;
    }

    for (int i = 0; i < match_count; i++) {
        if (matches[i].match_id == match_id) {
            return i;
        }
    }

    return -1;
}

void displayMatch(const struct Match *match)
{
    if (match == NULL) {
        return;
    }

    printf("\n========== MATCH DETAILS ==========\n");

    printf("Match ID: %d\n", match->match_id);
    printf("Date: %s\n", match->date);

    printf(
        "Teams: %s vs %s\n",
        match->team1_name,
        match->team2_name
    );

    printf("Venue: %s\n", match->venue);
    printf("City: %s\n", match->city);

    printf(
        "Format: %d overs, %d balls per over\n",
        match->overs,
        match->balls_per_over
    );

    printf("Toss Decision: %s\n", match->toss_decision);

    printf("Result: %s\n", match->result_type);

    printf("Player of the Match ID: %s\n",
           match->player_of_match_id);

    printf("Event: %s\n", match->event_name);
    printf("Season: %s\n", match->season);

    printf("===================================\n");
}

void displayMatches(const struct Match matches[], int match_count)
{
    if (matches == NULL || match_count <= 0) {
        return;
    }

    for (int i = 0; i < match_count; i++) {
        displayMatch(&matches[i]);
    }
}
