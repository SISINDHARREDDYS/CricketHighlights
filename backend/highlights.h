#ifndef HIGHLIGHTS_H
#define HIGHLIGHTS_H

#include "storage.h"

#define MAX_HIGHLIGHTS 2000

#define HIGHLIGHT_DESCRIPTION_LENGTH 150

#define EXPENSIVE_OVER_RUNS 15
#define PARTNERSHIP_MILESTONE_RUNS 50

enum HighlightType {
    BOUNDARY,
    WICKET_HIGHLIGHT,
    MILESTONE,
    HAT_TRICK,
    MAIDEN_OVER,
    EXPENSIVE_OVER,
    PARTNERSHIP,
    MATCH_RESULT
};

struct Highlight {

    int highlight_id;

    int match_id;
    int innings_number;

    int event_id;

    char player_id[PLAYER_ID_LENGTH];

    enum HighlightType type;

    char description[HIGHLIGHT_DESCRIPTION_LENGTH];
};

/* Initialize one highlight. */
void initializeHighlight(struct Highlight *highlight);

/* Convert highlight type into readable text. */
const char *highlightTypeToString(enum HighlightType type);

/* Generate all highlights for a selected match. */
int generateAllHighlights(
    const struct Database *database,
    int match_id,
    struct Highlight highlights[],
    int capacity
);

/* Display one highlight. */
void displayHighlight(const struct Highlight *highlight);

/* Display all generated highlights. */
void displayAllHighlights(
    const struct Highlight highlights[],
    int count
);

#endif
