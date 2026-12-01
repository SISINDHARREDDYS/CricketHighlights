#include <stdio.h>
#include <string.h>

#include "player.h"
#include "team.h"
#include "match.h"
#include "scoring.h"
#include "highlights.h"
#include "storage.h"

#define MAX_PLAYERS 22
#define MAX_TEAMS 2
#define MAX_EVENTS 100
#define MAX_HIGHLIGHTS 100
#define MAX_MATCHES 10

/* =========================================
   APPLICATION DATA
   ========================================= */

struct AppData
{
    struct Player players[MAX_PLAYERS];
    struct Team teams[MAX_TEAMS];
    struct Match match;

    struct Innings innings[2];

    struct BallEvent events[MAX_EVENTS];
    struct Highlight highlights[MAX_HIGHLIGHTS];

    int player_count;
    int event_count;
    int highlight_count;
};


/* =========================================
   FUNCTION DECLARATIONS
   ========================================= */

static int addSampleEvent(
    struct BallEvent events[],
    int *event_count,
    int innings_number,
    int over_number,
    int ball_number,
    int batsman_id,
    int bowler_id,
    int runs,
    enum EventType event_type
);

static int createSampleMatch(struct AppData *app);

static int saveMatchData(struct AppData *app);

static int loadAndDisplayData(void);


/* =========================================
   1. ADD SAMPLE BALL EVENT
   ========================================= */

static int addSampleEvent(
    struct BallEvent events[],
    int *event_count,
    int innings_number,
    int over_number,
    int ball_number,
    int batsman_id,
    int bowler_id,
    int runs,
    enum EventType event_type
)
{
    if (*event_count >= MAX_EVENTS)
        return -1;

    struct BallEvent *event = &events[*event_count];

    initializeBallEvent(event);

    event->event_id = *event_count + 1;
    event->innings_number = innings_number;
    event->over_number = over_number;
    event->ball_number = ball_number;
    event->batsman_id = batsman_id;
    event->bowler_id = bowler_id;
    event->runs_scored = runs;
    event->extras = 0;
    event->event_type = event_type;
    event->is_wicket = 0;
    event->is_bowler_wicket = 0;

    (*event_count)++;

    return 0;
}


/* =========================================
   2. CREATE SAMPLE MATCH
   ========================================= */

static int createSampleMatch(struct AppData *app)
{
    int result;
    int previous_runs;
    int player_index;
    int winner_id;

    printf("\n========== ADMIN MODE ==========\n");
    printf("Creating sample match...\n");


    /* -------------------------------------
       INITIALIZE PLAYERS
       ------------------------------------- */

    const char *player_names[MAX_PLAYERS] = {
        "India Player 1",
        "India Player 2",
        "India Player 3",
        "India Player 4",
        "India Player 5",
        "India Player 6",
        "India Player 7",
        "India Player 8",
        "India Player 9",
        "India Player 10",
        "India Player 11",

        "Australia Player 1",
        "Australia Player 2",
        "Australia Player 3",
        "Australia Player 4",
        "Australia Player 5",
        "Australia Player 6",
        "Australia Player 7",
        "Australia Player 8",
        "Australia Player 9",
        "Australia Player 10",
        "Australia Player 11"
    };

    const enum PlayerRole player_roles[MAX_PLAYERS] = {
        BATSMAN, BATSMAN, BATSMAN, BATSMAN,
        WICKET_KEEPER, ALL_ROUNDER, ALL_ROUNDER,
        BOWLER, BOWLER, BOWLER, BOWLER,

        BATSMAN, BATSMAN, BATSMAN, BATSMAN,
        WICKET_KEEPER, ALL_ROUNDER, ALL_ROUNDER,
        BOWLER, BOWLER, BOWLER, BOWLER
    };

    app->player_count = MAX_PLAYERS;

    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        initializePlayer(&app->players[i]);

        app->players[i].player_id = i + 1;

        snprintf(
            app->players[i].name,
            sizeof(app->players[i].name),
            "%s",
            player_names[i]
        );

        app->players[i].role = player_roles[i];
    }

    printf("%d players initialized.\n", app->player_count);


    /* -------------------------------------
       INITIALIZE TEAMS
       ------------------------------------- */

    for (int i = 0; i < MAX_TEAMS; i++)
    {
        initializeTeam(&app->teams[i]);
    }

    app->teams[0].team_id = 101;

    snprintf(
        app->teams[0].team_name,
        sizeof(app->teams[0].team_name),
        "India"
    );

    app->teams[1].team_id = 102;

    snprintf(
        app->teams[1].team_name,
        sizeof(app->teams[1].team_name),
        "Australia"
    );


    for (int i = 0; i < 11; i++)
    {
        result = addPlayerToTeam(
            &app->teams[0],
            app->players[i]
        );

        if (result != 0)
        {
            printf("Unable to add India player.\n");
            return -1;
        }
    }


    for (int i = 11; i < 22; i++)
    {
        result = addPlayerToTeam(
            &app->teams[1],
            app->players[i]
        );

        if (result != 0)
        {
            printf("Unable to add Australia player.\n");
            return -1;
        }
    }

    printf("Both teams initialized.\n");


    /* -------------------------------------
       INITIALIZE MATCH
       ------------------------------------- */

    initializeMatch(&app->match);

    result = setMatchDetails(
        &app->match,
        1001,
        "Chennai",
        20
    );

    if (result != 0)
        return -1;

    result = assignTeams(
        &app->match,
        &app->teams[0],
        &app->teams[1]
    );

    if (result != 0)
        return -1;

    result = startMatch(&app->match);

    if (result != 0)
        return -1;

    displayMatch(&app->match);


    /* -------------------------------------
       INITIALIZE INNINGS
       ------------------------------------- */

    initializeInnings(&app->innings[0]);
    initializeInnings(&app->innings[1]);

    app->innings[0].innings_number = 1;
    app->innings[0].batting_team_id = 101;
    app->innings[0].bowling_team_id = 102;

    app->innings[1].innings_number = 2;
    app->innings[1].batting_team_id = 102;
    app->innings[1].bowling_team_id = 101;


    /* -------------------------------------
       CREATE SAMPLE EVENTS
       ------------------------------------- */

    app->event_count = 0;

    /* India innings: 14 runs */

    if (addSampleEvent(app->events, &app->event_count,
                       1, 1, 1, 1, 19, 4, FOUR) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       1, 1, 2, 1, 19, 1, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       1, 1, 3, 1, 19, 6, SIX) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       1, 1, 4, 1, 19, 0, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       1, 1, 5, 1, 19, 2, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       1, 1, 6, 1, 19, 1, NORMAL_DELIVERY) != 0)
        return -1;


    /* Australia innings: 8 runs */

    if (addSampleEvent(app->events, &app->event_count,
                       2, 1, 1, 12, 8, 1, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       2, 1, 2, 12, 8, 1, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       2, 1, 3, 12, 8, 4, FOUR) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       2, 1, 4, 12, 8, 0, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       2, 1, 5, 12, 8, 1, NORMAL_DELIVERY) != 0)
        return -1;

    if (addSampleEvent(app->events, &app->event_count,
                       2, 1, 6, 12, 8, 1, NORMAL_DELIVERY) != 0)
        return -1;

    printf("%d ball events created.\n", app->event_count);


    /* -------------------------------------
       PROCESS EVENTS
       ------------------------------------- */

    app->highlight_count = 0;

    for (int i = 0; i < app->event_count; i++)
    {
        int innings_index = app->events[i].innings_number - 1;

        if (innings_index < 0 || innings_index > 1)
            return -1;

        struct Team *batting_team;

        if (app->innings[innings_index].batting_team_id ==
            app->match.team1.team_id)
        {
            batting_team = &app->match.team1;
        }
        else
        {
            batting_team = &app->match.team2;
        }

        player_index = findPlayer(
            batting_team,
            app->events[i].batsman_id
        );

        if (player_index == -1)
            return -1;

        previous_runs = batting_team->players[player_index].runs;

        result = processBallEvent(
            &app->innings[innings_index],
            &app->events[i],
            &app->match
        );

        if (result != 0)
            return -1;


        /* Generate boundary or wicket highlight */

        struct Highlight new_highlight;

        result = generateEventHighlight(
            &app->events[i],
            &new_highlight
        );

        if (result == -1)
            return -1;

        if (result == 1)
        {
            if (app->highlight_count >= MAX_HIGHLIGHTS)
                return -1;

            new_highlight.highlight_id =
                app->highlight_count + 1;

            app->highlights[app->highlight_count] =
                new_highlight;

            app->highlight_count++;
        }


        /* Generate milestone highlight */

        player_index = findPlayer(
            batting_team,
            app->events[i].batsman_id
        );

        if (player_index == -1)
            return -1;

        result = generateMilestoneHighlight(
            &batting_team->players[player_index],
            previous_runs,
            app->events[i].innings_number,
            &new_highlight
        );

        if (result == -1)
            return -1;

        if (result == 1)
        {
            if (app->highlight_count >= MAX_HIGHLIGHTS)
                return -1;

            new_highlight.highlight_id =
                app->highlight_count + 1;

            app->highlights[app->highlight_count] =
                new_highlight;

            app->highlight_count++;
        }
    }

    printf("All events processed successfully.\n");


    /* -------------------------------------
       DISPLAY MATCH INFORMATION
       ------------------------------------- */

    printf("\n========== MATCH SCORECARD ==========\n");

    displayScore(&app->innings[0]);
    displayScore(&app->innings[1]);

    printf("\n========== INDIA PLAYER STATISTICS ==========\n");

    displayTeamPlayers(&app->match.team1);

    printf("\n========== AUSTRALIA PLAYER STATISTICS ==========\n");

    displayTeamPlayers(&app->match.team2);

    printf("\n========== MATCH HIGHLIGHTS ==========\n");

    displayAllHighlights(
        app->highlights,
        app->highlight_count
    );


    /* -------------------------------------
       DETERMINE WINNER
       ------------------------------------- */

    if (app->innings[0].total_runs >
        app->innings[1].total_runs)
    {
        winner_id = app->innings[0].batting_team_id;
    }
    else if (app->innings[1].total_runs >
             app->innings[0].total_runs)
    {
        winner_id = app->innings[1].batting_team_id;
    }
    else
    {
        printf("Match is tied. Tie handling is not implemented.\n");
        return -1;
    }

    result = completeMatch(&app->match, winner_id);

    if (result != 0)
        return -1;

    printf("\n========== MATCH RESULT ==========\n");

    displayMatch(&app->match);

    return 0;
}


/* =========================================
   3. SAVE MATCH DATA
   ========================================= */

static int saveMatchData(struct AppData *app)
{
    int result;

    printf("\n========== SAVING MATCH DATA ==========\n");


    /* Copy updated statistics from match teams */

    for (int i = 0; i < app->match.team1.player_count; i++)
    {
        app->players[i] = app->match.team1.players[i];
    }

    for (int i = 0; i < app->match.team2.player_count; i++)
    {
        app->players[i + 11] = app->match.team2.players[i];
    }


    /* Save players */

    result = savePlayers(
        app->players,
        app->player_count
    );

    if (result != app->player_count)
    {
        printf("Failed to save players.\n");
        return -1;
    }


    /* Save team-player relationships */

    result = saveTeamPlayers(
        app->teams,
        MAX_TEAMS
    );

    if (result != 22)
    {
        printf("Failed to save team-player relationships.\n");
        return -1;
    }


    /* Save match */

    result = saveMatches(
        &app->match,
        1
    );

    if (result != 1)
    {
        printf("Failed to save match.\n");
        return -1;
    }


    /* Save ball events */

    result = saveBallEvents(
        app->events,
        app->event_count
    );

    if (result != app->event_count)
    {
        printf("Failed to save ball events.\n");
        return -1;
    }


    /* Save highlights */

    result = saveHighlights(
        app->highlights,
        app->highlight_count
    );

    if (result != app->highlight_count)
    {
        printf("Failed to save highlights.\n");
        return -1;
    }

    printf("All match data saved successfully!\n");

    return 0;
}


/* =========================================
   4. LOAD AND DISPLAY DATA
   ========================================= */

static int loadAndDisplayData(void)
{
    struct Player loaded_players[MAX_PLAYERS];
    struct Match loaded_matches[MAX_MATCHES];
    struct BallEvent loaded_events[MAX_EVENTS];
    struct Highlight loaded_highlights[MAX_HIGHLIGHTS];

    struct Team loaded_teams[MAX_TEAMS];

    int team_ids[MAX_PLAYERS];
    int player_ids[MAX_PLAYERS];

    int loaded_player_count;
    int loaded_match_count;
    int loaded_event_count;
    int loaded_highlight_count;
    int relationship_count;

    printf("\n========== VIEWER MODE ==========\n");


    /* -------------------------------------
       LOAD PLAYERS
       ------------------------------------- */

    loaded_player_count = loadPlayers(
        loaded_players,
        MAX_PLAYERS
    );

    if (loaded_player_count < 0)
    {
        printf("Failed to load players.\n");
        return -1;
    }


    /* -------------------------------------
       LOAD MATCHES
       ------------------------------------- */

    loaded_match_count = loadMatches(
        loaded_matches,
        MAX_MATCHES
    );

    if (loaded_match_count < 0)
    {
        printf("Failed to load matches.\n");
        return -1;
    }

    if (loaded_match_count == 0)
    {
        printf("No saved matches available.\n");
        return -1;
    }


    /* -------------------------------------
       LOAD BALL EVENTS
       ------------------------------------- */

    loaded_event_count = loadBallEvents(
        loaded_events,
        MAX_EVENTS
    );

    if (loaded_event_count < 0)
    {
        printf("Failed to load ball events.\n");
        return -1;
    }


    /* -------------------------------------
       LOAD HIGHLIGHTS
       ------------------------------------- */

    loaded_highlight_count = loadHighlights(
        loaded_highlights,
        MAX_HIGHLIGHTS
    );

    if (loaded_highlight_count < 0)
    {
        printf("Failed to load highlights.\n");
        return -1;
    }


    /* -------------------------------------
       RECONSTRUCT TEAMS
       ------------------------------------- */

    printf("\n========== TEAM RECONSTRUCTION ==========\n");

    if (loaded_matches[0].team1.team_id <= 0 ||
        loaded_matches[0].team2.team_id <= 0)
    {
        printf("Invalid team information in match file.\n");
        return -1;
    }

    for (int i = 0; i < MAX_TEAMS; i++)
    {
        initializeTeam(&loaded_teams[i]);
    }


    /* Restore team IDs and names */

    loaded_teams[0].team_id =
        loaded_matches[0].team1.team_id;

    snprintf(
        loaded_teams[0].team_name,
        sizeof(loaded_teams[0].team_name),
        "%s",
        loaded_matches[0].team1.team_name
    );

    loaded_teams[1].team_id =
        loaded_matches[0].team2.team_id;

    snprintf(
        loaded_teams[1].team_name,
        sizeof(loaded_teams[1].team_name),
        "%s",
        loaded_matches[0].team2.team_name
    );


    /* Load team-player relationships */

    relationship_count = loadTeamPlayers(
        team_ids,
        player_ids,
        MAX_PLAYERS
    );

    if (relationship_count < 0)
    {
        printf("Failed to load team-player relationships.\n");
        return -1;
    }

    printf("Relationships loaded: %d\n", relationship_count);


    /* Reconstruct team rosters */

    if (reconstructTeams(
            loaded_teams,
            MAX_TEAMS,
            loaded_players,
            loaded_player_count,
            team_ids,
            player_ids,
            relationship_count
        ) != 0)
    {
        printf("Team reconstruction failed.\n");
        return -1;
    }

    printf("Teams reconstructed successfully!\n");


    /* -------------------------------------
       DISPLAY TEAMS
       ------------------------------------- */

    printf("\n========== RECONSTRUCTED TEAMS ==========\n");

    for (int i = 0; i < MAX_TEAMS; i++)
    {
        displayTeam(&loaded_teams[i]);

        printf("\nTeam Players:\n");

        displayTeamPlayers(&loaded_teams[i]);
    }


    /* -------------------------------------
       DISPLAY LOADING RESULTS
       ------------------------------------- */

    printf("\n========== LOADING RESULTS ==========\n");

    printf("Players loaded: %d\n", loaded_player_count);
    printf("Matches loaded: %d\n", loaded_match_count);
    printf("Ball events loaded: %d\n", loaded_event_count);
    printf("Highlights loaded: %d\n", loaded_highlight_count);


    /* -------------------------------------
       DISPLAY PLAYERS
       ------------------------------------- */

    printf("\n========== LOADED PLAYERS ==========\n");

    displayPlayer(
        loaded_players,
        loaded_player_count
    );


    /* -------------------------------------
       DISPLAY MATCHES
       ------------------------------------- */

    printf("\n========== LOADED MATCHES ==========\n");

    for (int i = 0; i < loaded_match_count; i++)
    {
        displayMatch(&loaded_matches[i]);
    }


    /* -------------------------------------
       DISPLAY EVENTS
       ------------------------------------- */

    printf("\n========== LOADED EVENTS ==========\n");

    for (int i = 0; i < loaded_event_count; i++)
    {
        displayBallEvent(&loaded_events[i]);
    }


    /* -------------------------------------
       DISPLAY HIGHLIGHTS
       ------------------------------------- */

    printf("\n========== LOADED HIGHLIGHTS ==========\n");

    displayAllHighlights(
        loaded_highlights,
        loaded_highlight_count
    );

    printf("\nViewer operation completed successfully!\n");

    return 0;
}


/* =========================================
   5. MAIN FUNCTION
   ========================================= */

int main(void)
{
    int choice;

    struct AppData app;

    do
    {
        printf("\n========================================\n");
        printf("       CRICKET HIGHLIGHTS SYSTEM\n");
        printf("========================================\n");

        printf("1. Admin - Create and Save Match\n");
        printf("2. Viewer - View Saved Match Data\n");
        printf("3. Exit\n");

        printf("\nEnter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Invalid input.\n");

            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
                /* Clear invalid input */
            }

            continue;
        }

        switch (choice)
        {
            case 1:

                if (createSampleMatch(&app) == 0)
                {
                    saveMatchData(&app);
                }
                else
                {
                    printf("Match creation failed.\n");
                }

                break;


            case 2:

                loadAndDisplayData();

                break;


            case 3:

                printf("\nExiting Cricket Highlights System.\n");

                break;


            default:

                printf("\nInvalid choice. Try again.\n");

                break;
        }

    } while (choice != 3);

    return 0;
}
