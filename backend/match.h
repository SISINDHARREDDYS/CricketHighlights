#ifndef MATCH_H
#define MATCH_H

#define MATCH_DATE_LENGTH 16
#define MATCH_TEAM_NAME_LENGTH 50
#define MATCH_VENUE_LENGTH 120
#define MATCH_CITY_LENGTH 80
#define MATCH_DECISION_LENGTH 16
#define MATCH_RESULT_LENGTH 32
#define MATCH_PLAYER_ID_LENGTH 20
#define MATCH_EVENT_LENGTH 120
#define MATCH_SEASON_LENGTH 20

struct Match {
    int match_id;

    char date[MATCH_DATE_LENGTH];

    int team1_id;
    int team2_id;

    char team1_name[MATCH_TEAM_NAME_LENGTH];
    char team2_name[MATCH_TEAM_NAME_LENGTH];

    char venue[MATCH_VENUE_LENGTH];
    char city[MATCH_CITY_LENGTH];

    int overs;
    int balls_per_over;

    int toss_winner_id;
    char toss_decision[MATCH_DECISION_LENGTH];

    int winner_id;
    char result_type[MATCH_RESULT_LENGTH];

    char player_of_match_id[MATCH_PLAYER_ID_LENGTH];

    char event_name[MATCH_EVENT_LENGTH];
    char season[MATCH_SEASON_LENGTH];
};

/* Initialize an empty match. */
void initializeMatch(struct Match *match);

/* Find a match by its ID. Returns array index or -1. */
int findMatchById(
    const struct Match matches[],
    int match_count,
    int match_id
);

/* Display one match. */
void displayMatch(const struct Match *match);

/* Display all matches. */
void displayMatches(const struct Match matches[], int match_count);

#endif
