#ifndef STORAGE_H
#define STORAGE_H

#include "player.h"
#include "team.h"
#include "match.h"
#include "scoring.h"
#include "match_records.h"

/* Maximum supported records in memory. */

#define MAX_PLAYERS 200
#define MAX_TEAMS 20
#define MAX_MATCHES 100

#define MAX_MATCH_PLAYERS 500
#define MAX_INNINGS 300

#define MAX_EVENTS 5000

#define MAX_DISMISSALS 500
#define MAX_DISMISSAL_FIELDERS 500

#define MAX_REVIEWS 200
#define MAX_REPLACEMENTS 200

/*
 * Connects a player to a team in a particular match.
 */
struct MatchPlayer {
    int match_id;
    int team_id;
    char player_id[PLAYER_ID_LENGTH];
};

/*
 * Central database containing all historical records.
 */
struct Database {

    struct Player players[MAX_PLAYERS];
    int player_count;

    struct Team teams[MAX_TEAMS];
    int team_count;

    struct Match matches[MAX_MATCHES];
    int match_count;

    struct MatchPlayer match_players[MAX_MATCH_PLAYERS];
    int match_player_count;

    struct Innings innings[MAX_INNINGS];
    int innings_count;

    struct BallEvent events[MAX_EVENTS];
    int event_count;

    struct Dismissal dismissals[MAX_DISMISSALS];
    int dismissal_count;

    struct DismissalFielder dismissal_fielders[MAX_DISMISSAL_FIELDERS];
    int dismissal_fielder_count;

    struct Review reviews[MAX_REVIEWS];
    int review_count;

    struct Replacement replacements[MAX_REPLACEMENTS];
    int replacement_count;
};

/* Initialize an empty database. */
void initializeDatabase(struct Database *database);

/* Load all historical CSV files into memory. */
int loadDatabase(struct Database *database);

/* Display database record counts. */
void displayDatabaseSummary(const struct Database *database);

#endif
