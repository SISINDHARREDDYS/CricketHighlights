#include "storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

/* Historical CSV directory. */
#define DATA_DIRECTORY "data/historical_import/"

/* Maximum CSV record length. */
#define CSV_LINE_LENGTH 16384
#define CSV_MAX_FIELDS 25

/* -------------------------------------------------- */
/*                  CSV PARSER                        */
/* -------------------------------------------------- */

/*
 * Parse one CSV line.
 *
 * Supports:
 * - Comma-separated fields
 * - Quoted fields
 * - Commas inside quoted fields
 * - Escaped double quotes ("")
 *
 * Returns number of fields, or -1 on error.
 */
static int parseCSVLine(
    char *line,
    char *fields[],
    int max_fields
)
{
    if (line == NULL || fields == NULL || max_fields <= 0) {
        return -1;
    }

    char *src = line;
    char *dst = line;

    int field_count = 0;

    /* Remove line-ending characters. */
    line[strcspn(line, "\r\n")] = '\0';

    while (1) {

        if (field_count >= max_fields) {
            return -1;
        }

        fields[field_count++] = dst;

        /* Quoted field. */
        if (*src == '"') {

            src++;

            while (*src != '\0') {

                if (*src == '"') {

                    /* Escaped quote. */
                    if (src[1] == '"') {
                        *dst++ = '"';
                        src += 2;
                    }
                    else {
                        src++;
                        break;
                    }
                }
                else {
                    *dst++ = *src++;
                }
            }

            /* Closing quote must be followed by comma or end. */
            if (*src == ',') {
                src++;
                *dst++ = '\0';
                continue;
            }

            if (*src == '\0') {
                *dst = '\0';
                break;
            }

            return -1;
        }

        /* Unquoted field. */
        while (*src != '\0' && *src != ',') {
            *dst++ = *src++;
        }

        if (*src == ',') {
            src++;
            *dst++ = '\0';
            continue;
        }

        *dst = '\0';
        break;
    }

    return field_count;
}

/* -------------------------------------------------- */
/*                FIELD CONVERSION                    */
/* -------------------------------------------------- */

static int getInteger(const char *text, int *value)
{
    if (text == NULL || value == NULL) {
        return -1;
    }

    if (text[0] == '\0') {
        *value = 0;
        return 0;
    }

    errno = 0;

    char *end_pointer;

    long result = strtol(text, &end_pointer, 10);

    if (errno != 0 ||
        end_pointer == text ||
        *end_pointer != '\0' ||
        result < 0 ||
        result > 2147483647L) {
        return -1;
    }

    *value = (int)result;

    return 0;
}

static int getBoolean(const char *text, int *value)
{
    if (text == NULL || value == NULL) {
        return -1;
    }

    if (strcmp(text, "1") == 0 ||
        strcmp(text, "True") == 0 ||
        strcmp(text, "true") == 0) {

        *value = 1;
        return 0;
    }

    if (strcmp(text, "0") == 0 ||
        strcmp(text, "False") == 0 ||
        strcmp(text, "false") == 0 ||
        text[0] == '\0') {

        *value = 0;
        return 0;
    }

    return -1;
}

static int copyText(
    char destination[],
    size_t destination_size,
    const char *source
)
{
    if (destination == NULL ||
        source == NULL ||
        destination_size == 0) {
        return -1;
    }

    if (strlen(source) >= destination_size) {
        return -1;
    }

    snprintf(destination, destination_size, "%s", source);

    return 0;
}

/* -------------------------------------------------- */
/*                  CSV FILE HELPERS                  */
/* -------------------------------------------------- */

static FILE *openCSV(const char *filename)
{
    char path[256];

    int result = snprintf(
        path,
        sizeof(path),
        "%s%s",
        DATA_DIRECTORY,
        filename
    );

    if (result < 0 || (size_t)result >= sizeof(path)) {
        return NULL;
    }

    FILE *file = fopen(path, "r");

    if (file == NULL) {
        perror(path);
    }

    return file;
}

static int skipCSVHeader(FILE *file)
{
    char line[CSV_LINE_LENGTH];

    if (fgets(line, sizeof(line), file) == NULL) {
        return -1;
    }

    return 0;
}

static int readCSVRow(
    FILE *file,
    char line[],
    char *fields[],
    int expected_fields
)
{
    if (fgets(line, CSV_LINE_LENGTH, file) == NULL) {

        if (feof(file)) {
            return 0;
        }

        return -1;
    }

    /* Detect a line that did not fit in the buffer. */
    if (strchr(line, '\n') == NULL && !feof(file)) {
        return -1;
    }

    int count = parseCSVLine(
        line,
        fields,
        CSV_MAX_FIELDS
    );

    if (count != expected_fields) {
        return -1;
    }

    return 1;
}

/* -------------------------------------------------- */
/*               DATABASE INITIALIZATION              */
/* -------------------------------------------------- */

void initializeDatabase(struct Database *database)
{
    if (database == NULL) {
        return;
    }

    memset(database, 0, sizeof(*database));
}

void displayDatabaseSummary(const struct Database *database)
{
    if (database == NULL) {
        return;
    }

    printf("\n========== DATABASE SUMMARY ==========\n");

    printf("Players: %d\n", database->player_count);
    printf("Teams: %d\n", database->team_count);
    printf("Matches: %d\n", database->match_count);

    printf("Match Players: %d\n", database->match_player_count);
    printf("Innings: %d\n", database->innings_count);

    printf("Events: %d\n", database->event_count);

    printf("Dismissals: %d\n", database->dismissal_count);

    printf(
        "Dismissal Fielders: %d\n",
        database->dismissal_fielder_count
    );

    printf("Reviews: %d\n", database->review_count);
    printf("Replacements: %d\n", database->replacement_count);

    printf("=======================================\n");
}

/* -------------------------------------------------- */
/*                  LOAD PLAYERS                      */
/* -------------------------------------------------- */

static int loadPlayers(struct Database *db)
{
    FILE *file = openCSV("players.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 2)) > 0) {

        if (db->player_count >= MAX_PLAYERS) {
            fclose(file);
            return -1;
        }

        struct Player *player =
            &db->players[db->player_count];

        initializePlayer(player);

        if (setPlayerDetails(
                player,
                fields[0],
                fields[1]
            ) != 0) {

            fclose(file);
            return -1;
        }

        db->player_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                LOAD PLAYER ROLES                   */
/* -------------------------------------------------- */

static int loadPlayerRoles(struct Database *db)
{
    FILE *file = openCSV("player_roles.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 2)) > 0) {

        int player_index = findPlayerById(
            db->players,
            db->player_count,
            fields[0]
        );

        if (player_index < 0) {
            printf("[ERROR] Unknown player ID in player_roles.csv: %s\n",
                   fields[0]);
            fclose(file);
            return -1;
        }

        struct Player *player = &db->players[player_index];

        if (player->role[0] != '\0') {
            printf("[ERROR] Duplicate player role entry: %s\n",
                   fields[0]);
            fclose(file);
            return -1;
        }

        if (setPlayerRole(player, fields[1]) != 0) {
            printf("[ERROR] Invalid role for player ID: %s\n",
                   fields[0]);
            fclose(file);
            return -1;
        }
    }

    fclose(file);

    if (status != 0) {
        return -1;
    }

    /* Assign a default role to players without a CSV entry. */
    for (int i = 0; i < db->player_count; i++) {

        if (db->players[i].role[0] == '\0') {

            if (setPlayerRole(
                    &db->players[i],
                    "Not recorded"
                ) != 0) {
                return -1;
            }
        }
    }

    return 0;
}

/* -------------------------------------------------- */
/*                    LOAD TEAMS                      */
/* -------------------------------------------------- */

static int loadTeams(struct Database *db)
{
    FILE *file = openCSV("teams.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 2)) > 0) {

        if (db->team_count >= MAX_TEAMS) {
            fclose(file);
            return -1;
        }

        struct Team *team = &db->teams[db->team_count];

        initializeTeam(team);

        int team_id;

        if (getInteger(fields[0], &team_id) != 0 ||
            setTeamDetails(team, team_id, fields[1]) != 0) {

            fclose(file);
            return -1;
        }

        db->team_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                   LOAD MATCHES                     */
/* -------------------------------------------------- */

static int loadMatches(struct Database *db)
{
    FILE *file = openCSV("matches.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 17)) > 0) {

        if (db->match_count >= MAX_MATCHES) {
            fclose(file);
            return -1;
        }

        struct Match *m = &db->matches[db->match_count];

        initializeMatch(m);

        if (getInteger(fields[0], &m->match_id) != 0 ||
            copyText(m->date, sizeof(m->date), fields[1]) != 0 ||
            getInteger(fields[2], &m->team1_id) != 0 ||
            getInteger(fields[3], &m->team2_id) != 0 ||
            copyText(m->team1_name, sizeof(m->team1_name), fields[4]) != 0 ||
            copyText(m->team2_name, sizeof(m->team2_name), fields[5]) != 0 ||
            copyText(m->venue, sizeof(m->venue), fields[6]) != 0 ||
            copyText(m->city, sizeof(m->city), fields[7]) != 0 ||
            getInteger(fields[8], &m->overs) != 0 ||
            getInteger(fields[9], &m->balls_per_over) != 0 ||
            getInteger(fields[10], &m->toss_winner_id) != 0 ||
            copyText(m->toss_decision, sizeof(m->toss_decision), fields[11]) != 0 ||
            getInteger(fields[12], &m->winner_id) != 0 ||
            copyText(m->result_type, sizeof(m->result_type), fields[13]) != 0 ||
            copyText(m->player_of_match_id, sizeof(m->player_of_match_id), fields[14]) != 0 ||
            copyText(m->event_name, sizeof(m->event_name), fields[15]) != 0 ||
            copyText(m->season, sizeof(m->season), fields[16]) != 0) {

            fclose(file);
            return -1;
        }

        db->match_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                LOAD MATCH PLAYERS                  */
/* -------------------------------------------------- */

static int loadMatchPlayers(struct Database *db)
{
    FILE *file = openCSV("match_players.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 3)) > 0) {

        if (db->match_player_count >= MAX_MATCH_PLAYERS) {
            fclose(file);
            return -1;
        }

        struct MatchPlayer *mp =
            &db->match_players[db->match_player_count];

        if (getInteger(fields[0], &mp->match_id) != 0 ||
            getInteger(fields[1], &mp->team_id) != 0 ||
            copyText(mp->player_id, sizeof(mp->player_id), fields[2]) != 0) {

            fclose(file);
            return -1;
        }

        db->match_player_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                   LOAD INNINGS                     */
/* -------------------------------------------------- */

static int loadInnings(struct Database *db)
{
    FILE *file = openCSV("innings.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 5)) > 0) {

        if (db->innings_count >= MAX_INNINGS) {
            fclose(file);
            return -1;
        }

        struct Innings *in = &db->innings[db->innings_count];

        initializeInnings(in);

        if (getInteger(fields[0], &in->match_id) != 0 ||
            getInteger(fields[1], &in->innings_number) != 0 ||
            getInteger(fields[2], &in->batting_team_id) != 0 ||
            getInteger(fields[3], &in->bowling_team_id) != 0 ||
            getBoolean(fields[4], &in->is_super_over) != 0) {

            fclose(file);
            return -1;
        }

        db->innings_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                    LOAD EVENTS                     */
/* -------------------------------------------------- */

static int loadEvents(struct Database *db)
{
    FILE *file = openCSV("events.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 19)) > 0) {

        if (db->event_count >= MAX_EVENTS) {
            fclose(file);
            return -1;
        }

        struct BallEvent *e = &db->events[db->event_count];

        memset(e, 0, sizeof(*e));

        if (getInteger(fields[0], &e->event_id) != 0 ||
            getInteger(fields[1], &e->match_id) != 0 ||
            getInteger(fields[2], &e->innings_number) != 0 ||
            getInteger(fields[3], &e->delivery_index) != 0 ||
            getInteger(fields[4], &e->over_number) != 0 ||
            copyText(e->actual_delivery, sizeof(e->actual_delivery), fields[5]) != 0 ||
            copyText(e->batter_id, sizeof(e->batter_id), fields[6]) != 0 ||
            copyText(e->non_striker_id, sizeof(e->non_striker_id), fields[7]) != 0 ||
            copyText(e->bowler_id, sizeof(e->bowler_id), fields[8]) != 0 ||
            getInteger(fields[9], &e->batter_runs) != 0 ||
            getInteger(fields[10], &e->extras) != 0 ||
            getInteger(fields[11], &e->total_runs) != 0 ||
            getInteger(fields[12], &e->wide_runs) != 0 ||
            getInteger(fields[13], &e->noball_runs) != 0 ||
            getInteger(fields[14], &e->bye_runs) != 0 ||
            getInteger(fields[15], &e->legbye_runs) != 0 ||
            getInteger(fields[16], &e->penalty_runs) != 0 ||
            getInteger(fields[17], &e->other_extras) != 0 ||
            getBoolean(fields[18], &e->is_legal_delivery) != 0) {

            fclose(file);
            return -1;
        }

        db->event_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                  LOAD DISMISSALS                   */
/* -------------------------------------------------- */

static int loadDismissals(struct Database *db)
{
    FILE *file = openCSV("dismissals.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 4)) > 0) {

        if (db->dismissal_count >= MAX_DISMISSALS) {
            fclose(file);
            return -1;
        }

        struct Dismissal *d =
            &db->dismissals[db->dismissal_count];

        initializeDismissal(d);

        if (getInteger(fields[0], &d->dismissal_id) != 0 ||
            getInteger(fields[1], &d->event_id) != 0 ||
            copyText(d->player_out_id, sizeof(d->player_out_id), fields[2]) != 0 ||
            copyText(d->dismissal_type, sizeof(d->dismissal_type), fields[3]) != 0) {

            fclose(file);
            return -1;
        }

        db->dismissal_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*               LOAD DISMISSAL FIELDERS              */
/* -------------------------------------------------- */

static int loadDismissalFielders(struct Database *db)
{
    FILE *file = openCSV("dismissal_fielders.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 3)) > 0) {

        if (db->dismissal_fielder_count >= MAX_DISMISSAL_FIELDERS) {
            fclose(file);
            return -1;
        }

        struct DismissalFielder *f =
            &db->dismissal_fielders[db->dismissal_fielder_count];

        initializeDismissalFielder(f);

        if (getInteger(fields[0], &f->dismissal_id) != 0 ||
            copyText(f->player_id, sizeof(f->player_id), fields[1]) != 0 ||
            getBoolean(fields[2], &f->is_substitute) != 0) {

            fclose(file);
            return -1;
        }

        db->dismissal_fielder_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                    LOAD REVIEWS                    */
/* -------------------------------------------------- */

static int loadReviews(struct Database *db)
{
    FILE *file = openCSV("reviews.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 10)) > 0) {

        if (db->review_count >= MAX_REVIEWS) {
            fclose(file);
            return -1;
        }

        struct Review *r = &db->reviews[db->review_count];

        initializeReview(r);

        if (getInteger(fields[0], &r->review_id) != 0 ||
            getInteger(fields[1], &r->match_id) != 0 ||
            getInteger(fields[2], &r->innings_number) != 0 ||
            getInteger(fields[3], &r->delivery_index) != 0 ||
            copyText(r->reviewing_team, sizeof(r->reviewing_team), fields[4]) != 0 ||
            copyText(r->umpire, sizeof(r->umpire), fields[5]) != 0 ||
            copyText(r->batter, sizeof(r->batter), fields[6]) != 0 ||
            copyText(r->decision, sizeof(r->decision), fields[7]) != 0 ||
            copyText(r->review_type, sizeof(r->review_type), fields[8]) != 0 ||
            getBoolean(fields[9], &r->umpires_call) != 0) {

            fclose(file);
            return -1;
        }

        db->review_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                 LOAD REPLACEMENTS                  */
/* -------------------------------------------------- */

static int loadReplacements(struct Database *db)
{
    FILE *file = openCSV("replacements.csv");

    if (file == NULL) {
        return -1;
    }

    if (skipCSVHeader(file) != 0) {
        fclose(file);
        return -1;
    }

    char line[CSV_LINE_LENGTH];
    char *fields[CSV_MAX_FIELDS];

    int status;

    while ((status = readCSVRow(file, line, fields, 8)) > 0) {

        if (db->replacement_count >= MAX_REPLACEMENTS) {
            fclose(file);
            return -1;
        }

        struct Replacement *r =
            &db->replacements[db->replacement_count];

        initializeReplacement(r);

        if (getInteger(fields[0], &r->replacement_id) != 0 ||
            getInteger(fields[1], &r->match_id) != 0 ||
            getInteger(fields[2], &r->innings_number) != 0 ||
            getInteger(fields[3], &r->delivery_index) != 0 ||
            copyText(r->player_in_id, sizeof(r->player_in_id), fields[4]) != 0 ||
            copyText(r->player_out_id, sizeof(r->player_out_id), fields[5]) != 0 ||
            copyText(r->reason, sizeof(r->reason), fields[6]) != 0 ||
            copyText(r->role, sizeof(r->role), fields[7]) != 0) {

            fclose(file);
            return -1;
        }

        db->replacement_count++;
    }

    fclose(file);

    return status == 0 ? 0 : -1;
}

/* -------------------------------------------------- */
/*                 LOAD COMPLETE DATABASE             */
/* -------------------------------------------------- */

int loadDatabase(struct Database *database)
{
    if (database == NULL) {
        return -1;
    }

    initializeDatabase(database);

    printf("\n========== LOADING HISTORICAL DATABASE ==========\n");

    if (loadPlayers(database) != 0) {
        printf("[ERROR] Failed to load players.csv\n");
        goto failure;
    }

    if (loadPlayerRoles(database) != 0) {
        printf("[ERROR] Failed to load player_roles.csv\n");
        goto failure;
    }

    if (loadTeams(database) != 0) {
        printf("[ERROR] Failed to load teams.csv\n");
        goto failure;
    }

    if (loadMatches(database) != 0) {
        printf("[ERROR] Failed to load matches.csv\n");
        goto failure;
    }

    if (loadMatchPlayers(database) != 0) {
        printf("[ERROR] Failed to load match_players.csv\n");
        goto failure;
    }

    if (loadInnings(database) != 0) {
        printf("[ERROR] Failed to load innings.csv\n");
        goto failure;
    }

    if (loadEvents(database) != 0) {
        printf("[ERROR] Failed to load events.csv\n");
        goto failure;
    }

    if (loadDismissals(database) != 0) {
        printf("[ERROR] Failed to load dismissals.csv\n");
        goto failure;
    }

    if (loadDismissalFielders(database) != 0) {
        printf("[ERROR] Failed to load dismissal_fielders.csv\n");
        goto failure;
    }

    if (loadReviews(database) != 0) {
        printf("[ERROR] Failed to load reviews.csv\n");
        goto failure;
    }

    if (loadReplacements(database) != 0) {
        printf("[ERROR] Failed to load replacements.csv\n");
        goto failure;
    }

    displayDatabaseSummary(database);

    printf("\n[SUCCESS] Historical database loaded.\n");

    return 0;

failure:

    initializeDatabase(database);

    printf("\n[ERROR] Database loading failed.\n");

    return -1;
}
