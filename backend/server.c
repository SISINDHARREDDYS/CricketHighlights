#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>

#include "server.h"
#include "civetweb.h"
#include "storage.h"
#include "validation.h"
#include "team.h"
#include "match.h"
#include "player.h"
#include "analytics.h"
#include "highlights.h"

static volatile sig_atomic_t server_running = 1;

static void handleServerShutdown(int signal_number)
{
    (void)signal_number;
    server_running = 0;
}

/* Maximum JSON response size: 1 MB */
#define API_RESPONSE_CAPACITY (1024 * 1024)

/* JSON response buffer */
struct JSONBuffer {
    char *data;
    size_t length;
    size_t capacity;
};


/* Initialize a JSON buffer */
static int initializeJSONBuffer(struct JSONBuffer *buffer)
{
    if (buffer == NULL)
        return -1;

    buffer->data = calloc(API_RESPONSE_CAPACITY, 1);

    if (buffer->data == NULL)
        return -1;

    buffer->length = 0;
    buffer->capacity = API_RESPONSE_CAPACITY;

    return 0;
}


/* Release JSON buffer memory */
static void freeJSONBuffer(struct JSONBuffer *buffer)
{
    if (buffer != NULL) {
        free(buffer->data);
        buffer->data = NULL;
        buffer->length = 0;
        buffer->capacity = 0;
    }
}


/* Append ordinary text to JSON buffer */
static int appendJSONText(
    struct JSONBuffer *buffer,
    const char *text
)
{
    if (buffer == NULL || buffer->data == NULL || text == NULL)
        return -1;

    size_t text_length = strlen(text);

    if (text_length >= buffer->capacity - buffer->length)
        return -1;

    memcpy(
        buffer->data + buffer->length,
        text,
        text_length
    );

    buffer->length += text_length;
    buffer->data[buffer->length] = '\0';

    return 0;
}


/* Append formatted text to JSON buffer */
static int appendJSONFormat(
    struct JSONBuffer *buffer,
    const char *format,
    ...
)
{
    if (buffer == NULL || buffer->data == NULL || format == NULL)
        return -1;

    size_t remaining = buffer->capacity - buffer->length;

    va_list arguments;
    va_start(arguments, format);

    int written = vsnprintf(
        buffer->data + buffer->length,
        remaining,
        format,
        arguments
    );

    va_end(arguments);

    if (written < 0 || (size_t)written >= remaining)
        return -1;

    buffer->length += (size_t)written;

    return 0;
}


/* Append an escaped JSON string */
static int appendJSONString(
    struct JSONBuffer *buffer,
    const char *text
)
{
    if (buffer == NULL || text == NULL)
        return -1;

    if (appendJSONText(buffer, "\"") != 0)
        return -1;

    for (const unsigned char *p = (const unsigned char *)text;
         *p != '\0';
         p++) {

        char escaped[8];

        switch (*p) {

            case '"':
                if (appendJSONText(buffer, "\\\"") != 0)
                    return -1;
                break;

            case '\\':
                if (appendJSONText(buffer, "\\\\") != 0)
                    return -1;
                break;

            case '\b':
                if (appendJSONText(buffer, "\\b") != 0)
                    return -1;
                break;

            case '\f':
                if (appendJSONText(buffer, "\\f") != 0)
                    return -1;
                break;

            case '\n':
                if (appendJSONText(buffer, "\\n") != 0)
                    return -1;
                break;

            case '\r':
                if (appendJSONText(buffer, "\\r") != 0)
                    return -1;
                break;

            case '\t':
                if (appendJSONText(buffer, "\\t") != 0)
                    return -1;
                break;

            default:

                if (*p < 0x20) {
                    snprintf(
                        escaped,
                        sizeof(escaped),
                        "\\u%04x",
                        (unsigned int)*p
                    );

                    if (appendJSONText(buffer, escaped) != 0)
                        return -1;
                }
                else {
                    char character[2] = {(char)*p, '\0'};

                    if (appendJSONText(buffer, character) != 0)
                        return -1;
                }

                break;
        }
    }

    return appendJSONText(buffer, "\"");
}


/* Send a JSON response */
static int sendJSONResponse(
    struct mg_connection *connection,
    int status,
    const char *response,
    size_t response_length
)
{
    if (connection == NULL || response == NULL)
        return status;

    const char *status_text = "OK";

    if (status == 400)
        status_text = "Bad Request";
    else if (status == 404)
        status_text = "Not Found";
    else if (status == 500)
        status_text = "Internal Server Error";

    mg_printf(
        connection,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n\r\n",
        status,
        status_text,
        response_length
    );

    size_t total_written = 0;

    while (total_written < response_length) {

        int written = mg_write(
            connection,
            response + total_written,
            response_length - total_written
        );

        if (written <= 0)
            break;

        total_written += (size_t)written;
    }

    return status;
}


/* Send a standard JSON error */
static int sendErrorResponse(
    struct mg_connection *connection,
    int status,
    const char *message
)
{
    struct JSONBuffer buffer;

    if (initializeJSONBuffer(&buffer) != 0)
        return status;

    int result = appendJSONText(&buffer, "{\"error\":");

    if (result == 0)
        result = appendJSONString(&buffer, message);

    if (result == 0)
        result = appendJSONText(&buffer, "}");

    if (result == 0) {
        sendJSONResponse(
            connection,
            status,
            buffer.data,
            buffer.length
        );
    }

    freeJSONBuffer(&buffer);

    return status;
}


/* Health endpoint */
static int healthHandler(
    struct mg_connection *connection,
    void *callback_data
)
{
    (void)callback_data;

    const char *response =
        "{\"status\":\"running\","
        "\"application\":\"Cricket Highlights System\"}";

    return sendJSONResponse(
        connection,
        200,
        response,
        strlen(response)
    );
}


/* Matches endpoint */
static int matchesHandler(
    struct mg_connection *connection,
    void *callback_data
)
{
    const struct Database *database =
        (const struct Database *)callback_data;

    if (database == NULL)
        return sendErrorResponse(
            connection, 500, "Database unavailable"
        );

    struct JSONBuffer buffer;

    if (initializeJSONBuffer(&buffer) != 0)
        return sendErrorResponse(
            connection, 500, "Memory allocation failed"
        );

    int result = appendJSONText(&buffer, "{\"matches\":[");

    for (int i = 0;
         result == 0 && i < database->match_count;
         i++) {

        const struct Match *match = &database->matches[i];

        if (i > 0)
            result = appendJSONText(&buffer, ",");

        if (result != 0)
            break;

        result = appendJSONFormat(
            &buffer,
            "{\"match_id\":%d,\"team1\":",
            match->match_id
        );

        if (result == 0)
            result = appendJSONString(
                &buffer, match->team1_name
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"team2\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, match->team2_name
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"date\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, match->date
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"venue\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, match->venue
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"city\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, match->city
            );

        if (result == 0)
            result = appendJSONFormat(
                &buffer,
                ",\"overs\":%d,\"result_type\":",
                match->overs
            );

        if (result == 0)
            result = appendJSONString(
                &buffer, match->result_type
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"winner\":");

        if (result == 0) {

            int team_index = findTeamById(
                database->teams,
                database->team_count,
                match->winner_id
            );

            if (team_index >= 0) {
                result = appendJSONString(
                    &buffer,
                    database->teams[team_index].team_name
                );
            }
            else {
                result = appendJSONText(&buffer, "null");
            }
        }

        if (result == 0)
            result = appendJSONText(&buffer, "}");
    }

    if (result == 0)
        result = appendJSONText(&buffer, "]}");

    if (result != 0) {
        freeJSONBuffer(&buffer);

        return sendErrorResponse(
            connection, 500, "Unable to build matches response"
        );
    }

    int status = sendJSONResponse(
        connection,
        200,
        buffer.data,
        buffer.length
    );

    freeJSONBuffer(&buffer);

    return status;
}


/* Players endpoint */
static int playersHandler(
    struct mg_connection *connection,
    void *callback_data
)
{
    const struct Database *database =
        (const struct Database *)callback_data;

    if (database == NULL)
        return sendErrorResponse(
            connection, 500, "Database unavailable"
        );

    struct JSONBuffer buffer;

    if (initializeJSONBuffer(&buffer) != 0)
        return sendErrorResponse(
            connection, 500, "Memory allocation failed"
        );

    int result = appendJSONText(&buffer, "{\"players\":[");

    for (int i = 0;
         result == 0 && i < database->player_count;
         i++) {

        const struct Player *player = &database->players[i];

        if (i > 0)
            result = appendJSONText(&buffer, ",");

        if (result != 0)
            break;

        result = appendJSONText(&buffer, "{\"player_id\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, player->player_id
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"name\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, player->name
            );

        if (result == 0)
            result = appendJSONText(&buffer, "}");
    }

    if (result == 0)
        result = appendJSONText(&buffer, "]}");

    if (result != 0) {
        freeJSONBuffer(&buffer);

        return sendErrorResponse(
            connection, 500, "Unable to build players response"
        );
    }

    int status = sendJSONResponse(
        connection,
        200,
        buffer.data,
        buffer.length
    );

    freeJSONBuffer(&buffer);

    return status;
}

/* Return aggregated statistics for all players */

static int playerStatsHandler(
    struct mg_connection *connection,
    void *callback_data
)
{
    const struct Database *database =
        (const struct Database *)callback_data;

    if (database == NULL) {
        return sendErrorResponse(
            connection, 500, "Database unavailable"
        );
    }

    /*
     * A missing match_id means overall statistics.
     * A supplied match_id means match-specific statistics.
     */
    int selected_match_id = 0;

    const struct mg_request_info *request_info =
        mg_get_request_info(connection);

    if (request_info == NULL) {
        return sendErrorResponse(
            connection, 400, "Invalid request"
        );
    }

    if (request_info->query_string != NULL) {

        char match_id_text[20];

        int query_result = mg_get_var(
            request_info->query_string,
            strlen(request_info->query_string),
            "match_id",
            match_id_text,
            sizeof(match_id_text)
        );

        if (query_result >= 0) {

            char *end_pointer;
            errno = 0;

            long match_id = strtol(
                match_id_text,
                &end_pointer,
                10
            );

            if (errno != 0 ||
                end_pointer == match_id_text ||
                *end_pointer != '\0' ||
                match_id <= 0 ||
                match_id > INT_MAX) {

                return sendErrorResponse(
                    connection, 400, "Invalid match_id"
                );
            }

            selected_match_id = (int)match_id;

            if (findMatchById(
                    database->matches,
                    database->match_count,
                    selected_match_id
                ) < 0) {

                return sendErrorResponse(
                    connection, 404, "Match not found"
                );
            }

        } else if (query_result == -2) {

            return sendErrorResponse(
                connection, 400, "match_id is too long"
            );
        }
    }

    struct JSONBuffer buffer;

    if (initializeJSONBuffer(&buffer) != 0) {
        return sendErrorResponse(
            connection, 500, "Memory allocation failed"
        );
    }

    int result;

    if (selected_match_id > 0) {
        result = appendJSONFormat(
            &buffer,
            "{\"match_id\":%d,\"players\":[",
            selected_match_id
        );
    } else {
        result = appendJSONText(
            &buffer, "{\"match_id\":null,\"players\":["
        );
    }

    int players_written = 0;

    for (int i = 0;
         result == 0 && i < database->player_count;
         i++) {

        const struct Player *player =
            &database->players[i];

        /*
         * In match-specific mode, include only players
         * listed in match_players.csv for this match.
         */
        if (selected_match_id > 0) {

            int participated = 0;

            for (int j = 0;
                 j < database->match_player_count;
                 j++) {

                const struct MatchPlayer *membership =
                    &database->match_players[j];

                if (membership->match_id == selected_match_id &&
                    strcmp(
                        membership->player_id,
                        player->player_id
                    ) == 0) {

                    participated = 1;
                    break;
                }
            }

            if (!participated) {
                continue;
            }
        }

        long long total_runs = 0;
        long long total_balls_faced = 0;
        long long total_fours = 0;
        long long total_sixes = 0;
        long long total_wickets = 0;
        long long total_runs_conceded = 0;
        long long total_balls_bowled = 0;

        double total_overs_bowled = 0.0;

        /*
         * Calculate statistics across all innings in overall
         * mode, or only the selected match's innings.
         */
        for (int j = 0;
             j < database->innings_count;
             j++) {

            const struct Innings *innings =
                &database->innings[j];

            if (selected_match_id > 0 &&
                innings->match_id != selected_match_id) {

                continue;
            }

            int match_index = findMatchById(
                database->matches,
                database->match_count,
                innings->match_id
            );

            if (match_index < 0) {
                result = -1;
                break;
            }

            const struct Match *match =
                &database->matches[match_index];

            if (match->balls_per_over <= 0) {
                result = -1;
                break;
            }

            struct BattingStats batting;

            if (calculateBattingStats(
                    database,
                    innings->match_id,
                    innings->innings_number,
                    player->player_id,
                    &batting
                ) != 0) {

                result = -1;
                break;
            }

            struct BowlingStats bowling;

            if (calculateBowlingStats(
                    database,
                    innings->match_id,
                    innings->innings_number,
                    player->player_id,
                    &bowling
                ) != 0) {

                result = -1;
                break;
            }

            total_runs += batting.runs;
            total_balls_faced += batting.balls_faced;
            total_fours += batting.fours;
            total_sixes += batting.sixes;

            total_wickets += bowling.wickets;
            total_runs_conceded += bowling.runs_conceded;
            total_balls_bowled += bowling.balls_bowled;

            total_overs_bowled +=
                (double)bowling.balls_bowled /
                match->balls_per_over;
        }

        if (result != 0) {
            break;
        }

        struct FieldingStats fielding;
        initializeFieldingStats(&fielding);

        if (selected_match_id > 0) {
            if (calculateFieldingStats(
                    database,
                    selected_match_id,
                    player->player_id,
                    &fielding
                ) != 0) {
                result = -1;
                break;
            }
        }

        int player_team_id = 0;
        const char *player_team_name = NULL;

        if (selected_match_id > 0) {
            for (int j = 0;
                 j < database->match_player_count;
                 j++) {

                const struct MatchPlayer *membership =
                    &database->match_players[j];

                if (membership->match_id == selected_match_id &&
                    strcmp(
                        membership->player_id,
                        player->player_id
                    ) == 0) {

                    player_team_id = membership->team_id;
                    break;
                }
            }

            int team_index = findTeamById(
                database->teams,
                database->team_count,
                player_team_id
            );

            if (team_index < 0) {
                result = -1;
                break;
            }

            player_team_name =
                database->teams[team_index].team_name;
        }

        double strike_rate = 0.0;
        double economy = 0.0;

        if (total_balls_faced > 0) {
            strike_rate =
                ((double)total_runs /
                 total_balls_faced) * 100.0;
        }

        if (total_overs_bowled > 0.0) {
            economy =
                (double)total_runs_conceded /
                total_overs_bowled;
        }

        if (players_written > 0) {
            result = appendJSONText(&buffer, ",");
        }

        if (result != 0) {
            break;
        }

        result = appendJSONText(
            &buffer, "{\"player_id\":"
        );

        if (result == 0) {
            result = appendJSONString(
                &buffer, player->player_id
            );
        }

        if (result == 0) {
            result = appendJSONText(
                &buffer, ",\"name\":"
            );
        }

        if (result == 0) {
            result = appendJSONString(
                &buffer, player->name
            );
        }

        if (result == 0) {
            result = appendJSONText(
                &buffer, ",\"role\":"
            );
        }

        if (result == 0) {
            result = appendJSONString(
                &buffer, player->role
            );
        }

        if (result == 0 && selected_match_id > 0) {
            result = appendJSONFormat(
                &buffer,
                ",\"team_id\":%d,\"team_name\":",
                player_team_id
            );

            if (result == 0) {
                result = appendJSONString(
                    &buffer,
                    player_team_name
                );
            }
        }

        if (result == 0) {
            result = appendJSONText(
                &buffer, ",\"runs\":"
            );
        }

        if (result == 0) {
            result = appendJSONFormat(
                &buffer, "%lld", total_runs
            );
        }

        if (result == 0) {
            result = appendJSONText(
                &buffer, ",\"wickets\":"
            );
        }

        if (result == 0) {
            result = appendJSONFormat(
                &buffer, "%lld", total_wickets
            );
        }

        if (result == 0) {
            result = appendJSONText(
                &buffer, ",\"strike_rate\":"
            );
        }

        if (result == 0) {
            if (total_balls_faced > 0) {
                result = appendJSONFormat(
                    &buffer, "%.2f", strike_rate
                );
            } else {
                result = appendJSONText(
                    &buffer, "null"
                );
            }
        }

        if (result == 0) {
            result = appendJSONText(
                &buffer, ",\"economy\":"
            );
        }

        if (result == 0) {
            if (total_overs_bowled > 0.0) {
                result = appendJSONFormat(
                    &buffer, "%.2f", economy
                );
            } else {
                result = appendJSONText(
                    &buffer, "null"
                );
            }
        }

        /*
         * Additional performance details are returned only
         * in selected-match mode. Overall statistics retain
         * their existing response structure.
         */
        if (result == 0 && selected_match_id > 0) {
            result = appendJSONFormat(
                &buffer,
                ",\"balls_faced\":%lld,"
                "\"fours\":%lld,"
                "\"sixes\":%lld,"
                "\"balls_bowled\":%lld,"
                "\"runs_conceded\":%lld,"
                "\"catches\":%d,"
                "\"run_outs\":%d,"
                "\"stumpings\":%d",
                total_balls_faced,
                total_fours,
                total_sixes,
                total_balls_bowled,
                total_runs_conceded,
                fielding.catches,
                fielding.run_outs,
                fielding.stumpings
            );
        }

        if (result == 0) {
            result = appendJSONText(&buffer, "}");
        }

        if (result == 0) {
            players_written++;
        }
    }

    if (result == 0) {
        result = appendJSONText(&buffer, "]}");
    }

    if (result != 0) {
        freeJSONBuffer(&buffer);

        return sendErrorResponse(
            connection,
            500,
            "Unable to calculate player statistics"
        );
    }

    int status = sendJSONResponse(
        connection,
        200,
        buffer.data,
        buffer.length
    );

    freeJSONBuffer(&buffer);

    return status;
}

/* Highlights endpoint */
static int highlightsHandler(
    struct mg_connection *connection,
    void *callback_data
)
{
    const struct Database *database =
        (const struct Database *)callback_data;

    if (database == NULL)
        return sendErrorResponse(
            connection, 500, "Database unavailable"
        );

    const struct mg_request_info *request_info =
        mg_get_request_info(connection);

    if (request_info == NULL ||
        request_info->query_string == NULL) {

        return sendErrorResponse(
            connection, 400, "Missing match_id parameter"
        );
    }

    char match_id_text[20];

    int query_result = mg_get_var(
        request_info->query_string,
        strlen(request_info->query_string),
        "match_id",
        match_id_text,
        sizeof(match_id_text)
    );

    if (query_result < 0)
        return sendErrorResponse(
            connection, 400, "Invalid or missing match_id"
        );

    char *end_pointer;

    errno = 0;

    long match_id = strtol(
        match_id_text,
        &end_pointer,
        10
    );

    if (errno != 0 ||
        end_pointer == match_id_text ||
        *end_pointer != '\0' ||
        match_id <= 0 ||
        match_id > INT_MAX) {

        return sendErrorResponse(
            connection, 400, "Invalid match_id"
        );
    }

    if (findMatchById(
            database->matches,
            database->match_count,
            (int)match_id
        ) < 0) {

        return sendErrorResponse(
            connection, 404, "Match not found"
        );
    }

    struct Highlight *highlights = calloc(
        MAX_HIGHLIGHTS,
        sizeof(struct Highlight)
    );

    if (highlights == NULL)
        return sendErrorResponse(
            connection, 500, "Memory allocation failed"
        );

    int count = generateAllHighlights(
        database,
        (int)match_id,
        highlights,
        MAX_HIGHLIGHTS
    );

    if (count < 0) {
        free(highlights);

        return sendErrorResponse(
            connection, 500, "Highlight generation failed"
        );
    }

    struct JSONBuffer buffer;

    if (initializeJSONBuffer(&buffer) != 0) {
        free(highlights);

        return sendErrorResponse(
            connection, 500, "Memory allocation failed"
        );
    }

    int result = appendJSONFormat(
        &buffer,
        "{\"match_id\":%ld,\"highlights\":[",
        match_id
    );

    for (int i = 0; result == 0 && i < count; i++) {

        const struct Highlight *highlight = &highlights[i];

        const struct BallEvent *event = NULL;

        /* Find the original delivery associated with this highlight. */
        for (int j = 0; j < database->event_count; j++) {
            if (database->events[j].match_id == highlight->match_id &&
                database->events[j].event_id == highlight->event_id) {
                event = &database->events[j];
                break;
            }
        }

        if (i > 0)
            result = appendJSONText(&buffer, ",");

        if (result != 0)
            break;

        result = appendJSONFormat(
            &buffer,
            "{\"highlight_id\":%d,"
            "\"event_id\":%d,"
            "\"innings_number\":%d,"
            "\"over_number\":",
            highlight->highlight_id,
            highlight->event_id,
            highlight->innings_number
        );

        if (result == 0) {
            if (event != NULL)
                result = appendJSONFormat(
                    &buffer, "%d", event->over_number
                );
            else
                result = appendJSONText(&buffer, "null");
        }

        if (result == 0)
            result = appendJSONText(&buffer, ",\"actual_delivery\":");

        if (result == 0) {
            if (event != NULL)
                result = appendJSONString(
                    &buffer, event->actual_delivery
                );
            else
                result = appendJSONText(&buffer, "null");
        }

        if (result == 0)
            result = appendJSONText(&buffer, ",\"player_id\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, highlight->player_id
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"type\":");

        if (result == 0)
            result = appendJSONString(
                &buffer,
                highlightTypeToString(highlight->type)
            );

        if (result == 0)
            result = appendJSONText(&buffer, ",\"description\":");

        if (result == 0)
            result = appendJSONString(
                &buffer, highlight->description
            );

        if (result == 0)
            result = appendJSONText(&buffer, "}");
    }

    if (result == 0)
        result = appendJSONText(&buffer, "]}");

    free(highlights);

    if (result != 0) {
        freeJSONBuffer(&buffer);

        return sendErrorResponse(
            connection, 500, "Unable to build highlights response"
        );
    }

    int status = sendJSONResponse(
        connection,
        200,
        buffer.data,
        buffer.length
    );

    freeJSONBuffer(&buffer);

    return status;
}


/* Start HTTP server */
int startServer(void)
{
    /*
       Static storage ensures that the database remains
       available throughout the server's lifetime.
    */
    static struct Database database;

    printf("\n========== CRICKET HIGHLIGHTS SERVER ==========\n");

    printf("\nInitializing database...\n");

    initializeDatabase(&database);

    printf("Loading historical CSV database...\n");

    if (loadDatabase(&database) != 0) {
        printf("[ERROR] Database loading failed.\n");
        return -1;
    }

    printf("[SUCCESS] Database loaded.\n");

    displayDatabaseSummary(&database);

    printf("\nValidating database...\n");

    if (validateDatabase(&database) != 1) {
        printf("[ERROR] Database validation failed.\n");
        return -1;
    }

    printf("[SUCCESS] Database validation passed.\n");

    /*
       Use the hosting platform's PORT environment variable
       when available. Keep 8080 as the local default.
    */
    const char *port_env = getenv("PORT");
    char port_string[6] = "8080";

    if (port_env != NULL && port_env[0] != 0) {
        char *endptr = NULL;

        errno = 0;
        long port = strtol(port_env, &endptr, 10);

        if (errno != 0 ||
            endptr == port_env ||
            *endptr != 0 ||
            port < 1 ||
            port > 65535) {
            fprintf(stderr, "[ERROR] Invalid PORT environment variable.\n");
            return -1;
        }

        snprintf(port_string, sizeof(port_string), "%ld", port);
    }

    const char *options[] = {
        "listening_ports", port_string,
        "document_root", "./frontend",
        NULL
    };

    struct mg_callbacks callbacks;

    memset(&callbacks, 0, sizeof(callbacks));

    struct mg_context *server = mg_start(
        &callbacks,
        NULL,
        options
    );

    if (server == NULL) {
        printf("[ERROR] Failed to start HTTP server.\n");
        return -1;
    }

    /* Register API endpoints */

    mg_set_request_handler(
        server,
        "/api/health",
        healthHandler,
        &database
    );

    mg_set_request_handler(
        server,
        "/api/matches",
        matchesHandler,
        &database
    );

    mg_set_request_handler(
        server,
        "/api/players",
        playersHandler,
        &database
    );

    mg_set_request_handler(
    server,
    "/api/player-stats",
    playerStatsHandler,
    &database
    );

    mg_set_request_handler(
        server,
        "/api/highlights",
        highlightsHandler,
        &database
    );

    printf("\n[SUCCESS] Cricket Highlights Server Started!\n");

    printf("\nAvailable API endpoints:\n");

    printf("Health:     http://localhost:%s/api/health\n", port_string);
    printf("Matches:    http://localhost:%s/api/matches\n", port_string);
    printf("Players:    http://localhost:%s/api/players\n", port_string);
    printf("Player Stats: http://localhost:%s/api/player-stats\n", port_string);

    printf(
        "Highlights: http://localhost:%s/api/highlights?match_id=1478910\n",
        port_string
    );

    printf("\nPress Ctrl+C to stop the server.\n");

    signal(SIGINT, handleServerShutdown);
    signal(SIGTERM, handleServerShutdown);

    while (server_running) {
        sleep(1);
    }

    printf("\nShutting down Cricket Highlights Server...\n");

    mg_stop(server);

    printf("[SUCCESS] Server stopped cleanly.\n");

    return 0;
}
