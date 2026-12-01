#include "team.h"

#include <stdio.h>
#include <string.h>

void initializeTeam(struct Team *team)
{
    if (team == NULL) {
        return;
    }

    team->team_id = 0;
    team->team_name[0] = '\0';
}

int setTeamDetails(
    struct Team *team,
    int team_id,
    const char *team_name
)
{
    if (team == NULL ||
        team_name == NULL ||
        team_id <= 0 ||
        team_name[0] == '\0') {
        return -1;
    }

    if (strlen(team_name) >= TEAM_NAME_LENGTH) {
        return -1;
    }

    team->team_id = team_id;

    snprintf(
        team->team_name,
        sizeof(team->team_name),
        "%s",
        team_name
    );

    return 0;
}

int findTeamById(
    const struct Team teams[],
    int team_count,
    int team_id
)
{
    if (teams == NULL || team_count <= 0 || team_id <= 0) {
        return -1;
    }

    for (int i = 0; i < team_count; i++) {
        if (teams[i].team_id == team_id) {
            return i;
        }
    }

    return -1;
}

void displayTeam(const struct Team *team)
{
    if (team == NULL) {
        return;
    }

    printf("Team ID: %d\n", team->team_id);
    printf("Team Name: %s\n", team->team_name);
}

void displayTeams(const struct Team teams[], int team_count)
{
    if (teams == NULL || team_count <= 0) {
        return;
    }

    for (int i = 0; i < team_count; i++) {
        printf("\n---------- TEAM %d ----------\n", i + 1);
        displayTeam(&teams[i]);
    }
}
