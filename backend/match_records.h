#ifndef MATCH_RECORDS_H
#define MATCH_RECORDS_H

#define RECORD_PLAYER_ID_LENGTH 20
#define RECORD_TEXT_LENGTH 80

struct Dismissal {
    int dismissal_id;
    int event_id;

    char player_out_id[RECORD_PLAYER_ID_LENGTH];
    char dismissal_type[RECORD_TEXT_LENGTH];
};

struct DismissalFielder {
    int dismissal_id;

    char player_id[RECORD_PLAYER_ID_LENGTH];

    int is_substitute;
};

struct Review {
    int review_id;
    int match_id;
    int innings_number;
    int delivery_index;

    char reviewing_team[RECORD_TEXT_LENGTH];
    char umpire[RECORD_TEXT_LENGTH];
    char batter[RECORD_TEXT_LENGTH];

    char decision[RECORD_TEXT_LENGTH];
    char review_type[RECORD_TEXT_LENGTH];

    int umpires_call;
};

struct Replacement {
    int replacement_id;
    int match_id;
    int innings_number;
    int delivery_index;

    char player_in_id[RECORD_PLAYER_ID_LENGTH];
    char player_out_id[RECORD_PLAYER_ID_LENGTH];

    char reason[RECORD_TEXT_LENGTH];
    char role[RECORD_TEXT_LENGTH];
};

/* Initialization functions. */
void initializeDismissal(struct Dismissal *dismissal);

void initializeDismissalFielder(
    struct DismissalFielder *fielder
);

void initializeReview(struct Review *review);

void initializeReplacement(struct Replacement *replacement);

/* Display functions. */
void displayDismissal(const struct Dismissal *dismissal);

void displayReview(const struct Review *review);

void displayReplacement(const struct Replacement *replacement);

#endif
