#include <stdio.h>
#include <stdlib.h>

#include "../backend/storage.h"
#include "../backend/validation.h"

int main(void)
{
    printf("========== DATABASE LOADING TEST ==========\n");

    /* Allocate Database on the heap. */
    struct Database *database = malloc(sizeof(struct Database));

    if (database == NULL) {
        printf("[ERROR] Memory allocation failed.\n");
        return 1;
    }

    initializeDatabase(database);

    /* Load all historical CSV files. */
    if (loadDatabase(database) != 0) {
        printf("[FAIL] Database loading failed.\n");
        free(database);
        return 1;
    }
    /* Validate database relationships. */
    if (!validateDatabase(database)) {
        printf("\n[FAILURE] DATABASE RELATIONSHIP VALIDATION FAILED.\n");
        free(database);
        return 1;
     }

    printf("\n========== RECORD VALIDATION ==========\n");

    int passed = 1;

    if (database->player_count == 86) {
        printf("[PASS] Players: %d\n", database->player_count);
    } else {
        printf("[FAIL] Players: %d (expected 86)\n",
               database->player_count);
        passed = 0;
    }

    if (database->team_count == 4) {
        printf("[PASS] Teams: %d\n", database->team_count);
    } else {
        printf("[FAIL] Teams: %d (expected 4)\n",
               database->team_count);
        passed = 0;
    }

    if (database->match_count == 12) {
        printf("[PASS] Matches: %d\n", database->match_count);
    } else {
        printf("[FAIL] Matches: %d (expected 12)\n",
               database->match_count);
        passed = 0;
    }

    if (database->match_player_count == 264) {
        printf("[PASS] Match players: %d\n",
               database->match_player_count);
    } else {
        printf("[FAIL] Match players: %d (expected 264)\n",
               database->match_player_count);
        passed = 0;
    }

    if (database->innings_count == 24) {
        printf("[PASS] Innings: %d\n", database->innings_count);
    } else {
        printf("[FAIL] Innings: %d (expected 24)\n",
               database->innings_count);
        passed = 0;
    }

    if (database->event_count == 2691) {
        printf("[PASS] Events: %d\n", database->event_count);
    } else {
        printf("[FAIL] Events: %d (expected 2691)\n",
               database->event_count);
        passed = 0;
    }

    if (database->dismissal_count == 158) {
        printf("[PASS] Dismissals: %d\n",
               database->dismissal_count);
    } else {
        printf("[FAIL] Dismissals: %d (expected 158)\n",
               database->dismissal_count);
        passed = 0;
    }

    if (database->dismissal_fielder_count == 129) {
        printf("[PASS] Dismissal fielders: %d\n",
               database->dismissal_fielder_count);
    } else {
        printf("[FAIL] Dismissal fielders: %d (expected 129)\n",
               database->dismissal_fielder_count);
        passed = 0;
    }

    if (database->review_count == 22) {
        printf("[PASS] Reviews: %d\n", database->review_count);
    } else {
        printf("[FAIL] Reviews: %d (expected 22)\n",
               database->review_count);
        passed = 0;
    }

    if (database->replacement_count == 1) {
        printf("[PASS] Replacements: %d\n",
               database->replacement_count);
    } else {
        printf("[FAIL] Replacements: %d (expected 1)\n",
               database->replacement_count);
        passed = 0;
    }

    printf("\n========================================\n");

    if (passed) {
        printf("[SUCCESS] ALL DATABASE TESTS PASSED.\n");
    } else {
        printf("[FAILURE] SOME DATABASE TESTS FAILED.\n");
    }

    free(database);

    return passed ? 0 : 1;
}
