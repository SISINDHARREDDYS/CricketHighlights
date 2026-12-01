#ifndef PLAYER_H
#define PLAYER_H

#define PLAYER_ID_LENGTH 20
#define PLAYER_NAME_LENGTH 80
#define PLAYER_ROLE_LENGTH 30

struct Player {
    char player_id[PLAYER_ID_LENGTH];
    char name[PLAYER_NAME_LENGTH];
    char role[PLAYER_ROLE_LENGTH];
};

/* Initialize an empty player. */
void initializePlayer(struct Player *player);

/* Assign the player's identity. Returns 0 on success, -1 on failure. */
int setPlayerDetails(
    struct Player *player,
    const char *player_id,
    const char *name
);

/* Assign a validated primary cricketing role. */
int setPlayerRole(struct Player *player, const char *role);

/* Find a player by their Cricsheet ID. Returns array index or -1. */
int findPlayerById(
    const struct Player players[],
    int player_count,
    const char *player_id
);

/* Display one player. */
void displayPlayer(const struct Player *player);

/* Display an array of players. */
void displayPlayers(const struct Player players[], int player_count);

#endif
