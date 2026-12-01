#include "player.h"

#include <stdio.h>
#include <string.h>

void initializePlayer(struct Player *player)
{
    if (player == NULL) {
        return;
    }

    player->player_id[0] = '\0';
    player->name[0] = '\0';
    player->role[0] = '\0';
}

int setPlayerDetails(
    struct Player *player,
    const char *player_id,
    const char *name
)
{
    if (player == NULL ||
        player_id == NULL ||
        name == NULL ||
        player_id[0] == '\0' ||
        name[0] == '\0') {
        return -1;
    }

    if (strlen(player_id) >= PLAYER_ID_LENGTH ||
        strlen(name) >= PLAYER_NAME_LENGTH) {
        return -1;
    }

    snprintf(
        player->player_id,
        sizeof(player->player_id),
        "%s",
        player_id
    );

    snprintf(
        player->name,
        sizeof(player->name),
        "%s",
        name
    );

    return 0;
}

int setPlayerRole(struct Player *player, const char *role)
{
    if (player == NULL || role == NULL || role[0] == '\0') {
        return -1;
    }

    if (strcmp(role, "Batter") != 0 &&
        strcmp(role, "Bowler") != 0 &&
        strcmp(role, "All-rounder") != 0 &&
        strcmp(role, "Wicketkeeper") != 0 &&
        strcmp(role, "Not recorded") != 0) {
        return -1;
    }

    if (strlen(role) >= PLAYER_ROLE_LENGTH) {
        return -1;
    }

    snprintf(
        player->role,
        sizeof(player->role),
        "%s",
        role
    );

    return 0;
}

int findPlayerById(
    const struct Player players[],
    int player_count,
    const char *player_id
)
{
    if (players == NULL ||
        player_count <= 0 ||
        player_id == NULL ||
        player_id[0] == '\0') {
        return -1;
    }

    for (int i = 0; i < player_count; i++) {
        if (strcmp(players[i].player_id, player_id) == 0) {
            return i;
        }
    }

    return -1;
}

void displayPlayer(const struct Player *player)
{
    if (player == NULL) {
        return;
    }

    printf("Player ID: %s\n", player->player_id);
    printf("Player Name: %s\n", player->name);
    printf("Player Role: %s\n", player->role);
}

void displayPlayers(const struct Player players[], int player_count)
{
    if (players == NULL || player_count <= 0) {
        return;
    }

    for (int i = 0; i < player_count; i++) {
        printf("\n---------- PLAYER %d ----------\n", i + 1);
        displayPlayer(&players[i]);
    }
}
