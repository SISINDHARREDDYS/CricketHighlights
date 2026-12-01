#include "match_records.h"

#include <stdio.h>

void initializeDismissal(struct Dismissal *dismissal)
{
    if (dismissal == NULL) {
        return;
    }

    dismissal->dismissal_id = 0;
    dismissal->event_id = 0;

    dismissal->player_out_id[0] = '\0';
    dismissal->dismissal_type[0] = '\0';
}

void initializeDismissalFielder(
    struct DismissalFielder *fielder
)
{
    if (fielder == NULL) {
        return;
    }

    fielder->dismissal_id = 0;
    fielder->player_id[0] = '\0';
    fielder->is_substitute = 0;
}

void initializeReview(struct Review *review)
{
    if (review == NULL) {
        return;
    }

    review->review_id = 0;
    review->match_id = 0;
    review->innings_number = 0;
    review->delivery_index = 0;

    review->reviewing_team[0] = '\0';
    review->umpire[0] = '\0';
    review->batter[0] = '\0';

    review->decision[0] = '\0';
    review->review_type[0] = '\0';

    review->umpires_call = 0;
}

void initializeReplacement(struct Replacement *replacement)
{
    if (replacement == NULL) {
        return;
    }

    replacement->replacement_id = 0;
    replacement->match_id = 0;
    replacement->innings_number = 0;
    replacement->delivery_index = 0;

    replacement->player_in_id[0] = '\0';
    replacement->player_out_id[0] = '\0';

    replacement->reason[0] = '\0';
    replacement->role[0] = '\0';
}

void displayDismissal(const struct Dismissal *dismissal)
{
    if (dismissal == NULL) {
        return;
    }

    printf("\n---------- DISMISSAL ----------\n");

    printf("Dismissal ID: %d\n", dismissal->dismissal_id);
    printf("Event ID: %d\n", dismissal->event_id);

    printf("Player Out ID: %s\n", dismissal->player_out_id);
    printf("Dismissal Type: %s\n", dismissal->dismissal_type);
}

void displayReview(const struct Review *review)
{
    if (review == NULL) {
        return;
    }

    printf("\n---------- REVIEW ----------\n");

    printf("Review ID: %d\n", review->review_id);
    printf("Match ID: %d\n", review->match_id);
    printf("Innings: %d\n", review->innings_number);
    printf("Delivery Index: %d\n", review->delivery_index);

    printf("Reviewing Team: %s\n", review->reviewing_team);
    printf("Umpire: %s\n", review->umpire);
    printf("Batter: %s\n", review->batter);

    printf("Decision: %s\n", review->decision);
    printf("Review Type: %s\n", review->review_type);
    printf("Umpire's Call: %d\n", review->umpires_call);
}

void displayReplacement(const struct Replacement *replacement)
{
    if (replacement == NULL) {
        return;
    }

    printf("\n---------- REPLACEMENT ----------\n");

    printf("Replacement ID: %d\n", replacement->replacement_id);
    printf("Match ID: %d\n", replacement->match_id);
    printf("Innings: %d\n", replacement->innings_number);
    printf("Delivery Index: %d\n", replacement->delivery_index);

    printf("Player In ID: %s\n", replacement->player_in_id);
    printf("Player Out ID: %s\n", replacement->player_out_id);

    printf("Reason: %s\n", replacement->reason);
    printf("Role: %s\n", replacement->role);
}
