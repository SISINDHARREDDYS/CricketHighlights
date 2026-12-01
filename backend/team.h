#ifndef TEAM_H
#define TEAM_H

#define TEAM_NAME_LENGTH 50

struct Team {
    int team_id;
    char team_name[TEAM_NAME_LENGTH];
};

/* Initialize an empty team. */
void initializeTeam(struct Team *team);

/* Assign team details. Returns 0 on success, -1 on failure. */
int setTeamDetails(
    struct Team *team,
    int team_id,
    const char *team_name
);

/* Find a team by its ID. Returns array index or -1. */
int findTeamById(
    const struct Team teams[],
    int team_count,
    int team_id
);

/* Display one team. */
void displayTeam(const struct Team *team);

/* Display all teams. */
void displayTeams(const struct Team teams[], int team_count);

#endif
