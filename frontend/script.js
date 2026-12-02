// =====================================
// API CONFIGURATION
// =====================================

const API = {
    health: "/api/health",
    matches: "/api/matches",
    players: "/api/players",
    playerStats: "/api/player-stats",
    highlights: "/api/highlights"
};


// =====================================
// PLAYER PERFORMANCE STATE
// =====================================

// Overall player data received from the backend.
let allPlayers = [];

// Data currently displayed: overall or selected-match players.
let currentPlayerSource = [];

// Prevent older match requests from replacing newer selections.
let matchStatsRequestId = 0;
let highlightsRequestId = 0;

// True only while displaying a selected match.
let selectedMatchMode = false;

// Team order and over format for the selected match.
let currentMatchTeams = [];
let currentBallsPerOver = 6;


// =====================================
// FETCH API DATA
// =====================================

async function fetchAPI(endpoint) {

    const response = await fetch(endpoint);

    const data = await response.json();

    if (!response.ok) {
        throw new Error(data.error || "API request failed");
    }

    return data;
}


// =====================================
// BACKEND CONNECTION STATUS
// =====================================

async function checkServerStatus() {

    const statusElement =
        document.querySelector(".server-status");

    try {

        await fetchAPI(API.health);

        statusElement.replaceChildren();

        const dot = document.createElement("span");
        dot.className = "status-dot";

        statusElement.append(
            dot,
            document.createTextNode("Backend Connected")
        );

    } catch (error) {

        statusElement.textContent = "Backend Disconnected";

        console.error("Server connection error:", error);
    }
}


// =====================================
// LOAD MATCHES
// =====================================

async function loadMatches() {

    const data = await fetchAPI(API.matches);

    const matches = data.matches;

    document.getElementById("totalMatches").textContent =
        matches.length;

    displayMatches(matches);

    return matches;
}


// =====================================
// LOAD PLAYER STATISTICS
// =====================================

async function loadPlayers() {

    const data = await fetchAPI(API.playerStats);

    allPlayers = data.players;
    currentPlayerSource = allPlayers;
    selectedMatchMode = false;
    currentMatchTeams = [];

    document.getElementById("matchPlayerTeams").hidden = true;
    document.getElementById("overallPlayersTableWrapper").hidden = false;

    document.getElementById("totalPlayers").textContent =
        allPlayers.length;

    document.getElementById("playerStatsHeading").textContent =
        "Player Statistics";

    document.getElementById("playerStatsDescription").textContent =
        "Search and compare player performances across all available matches.";

    document.getElementById("viewAllPlayersButton").hidden = true;

    applyPlayerFilters();

    return allPlayers;
}


// =====================================
// LOAD MATCH HIGHLIGHTS
// =====================================

async function loadHighlights(
    matchId,
    matchTitle = "Selected Match",
    shouldNavigate = false
) {

    const requestId = ++highlightsRequestId;

    const container =
        document.getElementById("highlightsContainer");

    const heading =
        document.getElementById("highlightsHeading");

    container.textContent = "Loading highlights...";

    heading.textContent =
        `Match Highlights — ${matchTitle}`;

    if (shouldNavigate) {

        document.getElementById("matchHighlightsSection")
            .scrollIntoView({
                behavior: "smooth",
                block: "start"
            });

    }

    try {

        const data = await fetchAPI(
            `${API.highlights}?match_id=${encodeURIComponent(matchId)}`
        );

        // Ignore responses from older requests.
        if (requestId !== highlightsRequestId) {
            return;
        }

        const highlights = data.highlights;

        document.getElementById("totalHighlights").textContent =
            highlights.length;

        displayHighlights(highlights);

    } catch (error) {

        if (requestId !== highlightsRequestId) {
            return;
        }

        console.error("Highlight loading error:", error);

        container.textContent =
            "Unable to load highlights for this match.";

        document.getElementById("totalHighlights").textContent =
            "--";
    }
}

// =====================================
// DISPLAY MATCHES
// =====================================

function displayMatches(matches) {

    const container =
        document.getElementById("matchesContainer");

    container.replaceChildren();

    if (!matches.length) {

        container.textContent = "No matches available.";

        return;
    }

    matches.forEach(match => {

        const card = document.createElement("div");

        card.className = "match-card";

        const title = document.createElement("h3");

        title.textContent =
            `${match.team1} vs ${match.team2}`;

        const date = document.createElement("p");

        date.textContent = `Date: ${match.date}`;

        const venue = document.createElement("p");

        venue.textContent = `Venue: ${match.venue}`;

        const format = document.createElement("p");

        format.textContent =
            `Format: ${match.overs} overs`;

        const result = document.createElement("p");

        result.textContent =
            `Result: ${match.result_type}`;

        const winner = document.createElement("p");

        winner.className = "winner";

        winner.textContent = match.winner
            ? `Winner: ${match.winner}`
            : "No winner recorded";


        // Display statistics for this match only.
        const statsButton = document.createElement("button");

        statsButton.type = "button";
        statsButton.textContent = "View Match Stats";

        statsButton.addEventListener("click", async () => {

            await loadMatchPlayerStats(match);

        });


        // Keep the existing highlights action.
        const highlightsButton = document.createElement("button");

        highlightsButton.type = "button";
        highlightsButton.textContent = "View Highlights";

        highlightsButton.addEventListener("click", () => {

            const matchTitle =
                `${match.team1} vs ${match.team2}`;

            loadHighlights(
                match.match_id,
                matchTitle,
                true
            );

        });


        card.append(
            title,
            date,
            venue,
            format,
            result,
            winner,
            statsButton,
            highlightsButton
        );

        container.appendChild(card);

    });
}


// =====================================
// LOAD MATCH-SPECIFIC PLAYER STATISTICS
// =====================================

async function loadMatchPlayerStats(match) {

    const requestId = ++matchStatsRequestId;

    const description =
        document.getElementById("playerStatsDescription");

    description.textContent =
        "Loading statistics for this match...";

    try {

        const data = await fetchAPI(
            `${API.playerStats}?match_id=${encodeURIComponent(match.match_id)}`
        );

        // Ignore an older request if another match was selected.
        if (requestId !== matchStatsRequestId) {
            return;
        }

        currentPlayerSource = data.players;

        document.getElementById("totalPlayers").textContent =
            data.players.length;
        selectedMatchMode = true;
        currentMatchTeams = [match.team1, match.team2];
        currentBallsPerOver = Number(match.balls_per_over) || 6;

        document.getElementById("matchPlayerTeams").hidden = false;
        document.getElementById("overallPlayersTableWrapper").hidden = true;

        document.getElementById("playerStatsHeading").textContent =
            `Player Statistics — ${match.team1} vs ${match.team2}`;

        description.textContent =
            `Showing statistics from this match only. ${data.players.length} players participated.`;

        document.getElementById("viewAllPlayersButton").hidden = false;

        resetPlayerFilterInputs();

        applyPlayerFilters();

        document.getElementById("playerStatisticsSection")
            .scrollIntoView({
                behavior: "smooth",
                block: "start"
            });

    } catch (error) {

        if (requestId !== matchStatsRequestId) {
            return;
        }

        console.error("Match statistics loading error:", error);

        description.textContent =
            "Unable to load statistics for this match. Please try again.";

    }

}


// =====================================
// RESTORE OVERALL PLAYER STATISTICS
// =====================================

function showAllPlayers() {

    // Invalidate any match request still in progress.
    matchStatsRequestId++;

    currentPlayerSource = allPlayers;

    document.getElementById("totalPlayers").textContent =
        allPlayers.length;
    selectedMatchMode = false;
    currentMatchTeams = [];

    const teamContainer =
        document.getElementById("matchPlayerTeams");

    teamContainer.hidden = true;
    teamContainer.replaceChildren();

    document.getElementById("overallPlayersTableWrapper").hidden = false;

    document.getElementById("playerStatsHeading").textContent =
        "Player Statistics";

    document.getElementById("playerStatsDescription").textContent =
        "Search and compare player performances across all available matches.";

    document.getElementById("viewAllPlayersButton").hidden = true;

    resetPlayerFilterInputs();

    applyPlayerFilters();

}


// =====================================
// RESET PLAYER SEARCH AND SORT INPUTS
// =====================================

function resetPlayerFilterInputs() {

    document.getElementById("playerSearch").value = "";

    document.getElementById("playerSort").value = "default";

}


// =====================================
// PLAYER SEARCH AND SORTING
// =====================================

function initializePlayerControls() {

    const searchInput =
        document.getElementById("playerSearch");

    const sortSelect =
        document.getElementById("playerSort");

    const resetButton =
        document.getElementById("resetPlayerControls");

    const viewAllButton =
        document.getElementById("viewAllPlayersButton");


    searchInput.addEventListener("input", () => {

        applyPlayerFilters();

    });


    sortSelect.addEventListener("change", () => {

        applyPlayerFilters();

    });


    resetButton.addEventListener("click", () => {

        resetPlayerFilterInputs();

        applyPlayerFilters();

    });


    viewAllButton.addEventListener("click", () => {

        showAllPlayers();

    });

}


// =====================================
// APPLY PLAYER SEARCH AND SORTING
// =====================================

function applyPlayerFilters() {

    const searchInput =
        document.getElementById("playerSearch");

    const sortSelect =
        document.getElementById("playerSort");


    const searchText =
        searchInput.value.trim().toLowerCase();

    const sortOption =
        sortSelect.value;


    // Preserve original positions for default ordering.
    let filteredPlayers = currentPlayerSource.map(
        (player, index) => ({
            player: player,
            originalIndex: index
        })
    );


    // Search by player name.
    if (searchText !== "") {

        filteredPlayers = filteredPlayers.filter(item => {

            return item.player.name
                .toLowerCase()
                .includes(searchText);

        });

    }


    // Apply sorting.
    const sortParts = sortOption.split("-");

    const sortField = sortParts[0];

    const sortDirection = sortParts[1];


    if (sortOption !== "default") {

        filteredPlayers.sort((a, b) => {

            const playerA = a.player;
            const playerB = b.player;


            // Alphabetical sorting.
            if (sortField === "name") {

                const comparison =
                    playerA.name.localeCompare(playerB.name);

                if (comparison === 0) {
                    return a.originalIndex - b.originalIndex;
                }

                return sortDirection === "asc"
                    ? comparison
                    : -comparison;

            }


            // Numeric sorting.
            const valueA = playerA[sortField];
            const valueB = playerB[sortField];

            const missingA =
                valueA === null ||
                valueA === undefined ||
                !Number.isFinite(Number(valueA));

            const missingB =
                valueB === null ||
                valueB === undefined ||
                !Number.isFinite(Number(valueB));


            // Missing values always remain at the bottom.
            if (missingA && missingB) {
                return a.originalIndex - b.originalIndex;
            }

            if (missingA) {
                return 1;
            }

            if (missingB) {
                return -1;
            }


            const numberA = Number(valueA);
            const numberB = Number(valueB);

            if (numberA === numberB) {
                return a.originalIndex - b.originalIndex;
            }

            return sortDirection === "asc"
                ? numberA - numberB
                : numberB - numberA;

        });

    }


    // Remove wrapper objects before displaying.
    const resultPlayers = filteredPlayers.map(
        item => item.player
    );

    // Update the visible player count in both display modes.
    document.getElementById("playerResultsCount").textContent =
        resultPlayers.length;

    if (selectedMatchMode) {
        displayMatchPlayerTeams(resultPlayers);
    } else {
        displayPlayers(resultPlayers);
    }

}


// =====================================
// DISPLAY SELECTED-MATCH TEAM PANELS
// =====================================

function displayMatchPlayerTeams(players) {

    const container =
        document.getElementById("matchPlayerTeams");

    container.replaceChildren();

    if (!players.length) {
        const empty = document.createElement("p");
        empty.className = "empty-row";
        empty.textContent = "No players match your search.";
        container.appendChild(empty);
        return;
    }

    const teams = new Map();

    players.forEach(player => {
        const teamName = player.team_name || "Team not recorded";

        if (!teams.has(teamName)) {
            teams.set(teamName, []);
        }

        teams.get(teamName).push(player);
    });

    const orderedNames = [
        ...currentMatchTeams.filter(name => teams.has(name)),
        ...[...teams.keys()].filter(
            name => !currentMatchTeams.includes(name)
        )
    ];

    orderedNames.forEach(teamName => {

        const teamPlayers = teams.get(teamName);
        const teamPanel = document.createElement("section");
        teamPanel.className = "team-performance-panel";

        const heading = document.createElement("div");
        heading.className = "team-panel-heading";

        const title = document.createElement("h3");
        title.textContent = teamName;

        const count = document.createElement("span");
        count.className = "team-player-count";
        count.textContent = `${teamPlayers.length} players`;

        heading.append(title, count);

        const highestRuns = Math.max(
            ...teamPlayers.map(player => Number(player.runs) || 0)
        );

        const highestWickets = Math.max(
            ...teamPlayers.map(player => Number(player.wickets) || 0)
        );

        const cards = document.createElement("div");
        cards.className = "team-player-grid";

        teamPlayers.forEach(player => {

            const card = document.createElement("article");
            card.className = "player-performance-card";

            const playerHeading = document.createElement("div");
            playerHeading.className = "player-card-heading";

            const name = document.createElement("h4");
            name.textContent = player.name;

            const role = document.createElement("span");
            role.className = "player-role";
            role.textContent = player.role || "Not recorded";

            playerHeading.append(name, role);
            card.appendChild(playerHeading);

            const badges = document.createElement("div");
            badges.className = "player-badges";

            if (highestRuns > 0 &&
                Number(player.runs) === highestRuns) {
                const badge = document.createElement("span");
                badge.className = "player-badge top-batter";
                badge.textContent = "Top Batter";
                badges.appendChild(badge);
            }

            if (highestWickets > 0 &&
                Number(player.wickets) === highestWickets) {
                const badge = document.createElement("span");
                badge.className = "player-badge top-bowler";
                badge.textContent = "Top Bowler";
                badges.appendChild(badge);
            }

            if (badges.childElementCount > 0) {
                card.appendChild(badges);
            }

            const roleName =
                (player.role || "").trim().toLowerCase();

            const hasBatted =
                Number(player.balls_faced) > 0 ||
                Number(player.runs) > 0;

            const hasBowled =
                Number(player.balls_bowled) > 0;

            const hasFielded =
                Number(player.catches) > 0 ||
                Number(player.run_outs) > 0 ||
                Number(player.stumpings) > 0;

            const isBatter = roleName === "batter";
            const isBowler = roleName === "bowler";
            const isAllRounder = roleName === "all-rounder";
            const isWicketkeeper = roleName === "wicketkeeper";

            // Batters always receive their batting statistics.
            // Other roles receive batting statistics when they batted.
            const showBatting =
                isBatter ||
                ((isBowler || isAllRounder || isWicketkeeper ||
                  !roleName) && hasBatted);

            // Bowlers and all-rounders receive bowling statistics
            // only when they actually bowled.
            const showBowling =
                (isBowler || isAllRounder || !roleName) && hasBowled;

            if (showBatting) {
                appendPlayerMetricGroup(card, "Batting", [
                    ["Runs", player.runs ?? 0],
                    ["Balls", player.balls_faced ?? 0],
                    ["Fours", player.fours ?? 0],
                    ["Sixes", player.sixes ?? 0],
                    ["Strike Rate", player.strike_rate == null
                        ? "—"
                        : Number(player.strike_rate).toFixed(2)]
                ]);
            }

            if (showBowling) {
                const bowlingOvers =
                    `${Math.floor(player.balls_bowled / currentBallsPerOver)}.${player.balls_bowled % currentBallsPerOver}`;

                appendPlayerMetricGroup(card, "Bowling", [
                    ["Overs", bowlingOvers],
                    ["Runs", player.runs_conceded ?? 0],
                    ["Wickets", player.wickets ?? 0],
                    ["Economy", player.economy == null
                        ? "—"
                        : Number(player.economy).toFixed(2)]
                ]);
            }

            if (hasFielded) {
                appendPlayerMetricGroup(card, "Fielding", [
                    ["Catches", player.catches ?? 0],
                    ["Run-outs", player.run_outs ?? 0],
                    ["Stumpings", player.stumpings ?? 0]
                ]);
            }

            cards.appendChild(card);
        });

        teamPanel.append(heading, cards);
        container.appendChild(teamPanel);
    });
}


// =====================================
// BUILD A PLAYER STATISTIC GROUP
// =====================================

function appendPlayerMetricGroup(card, title, metrics) {

    const group = document.createElement("div");
    group.className = "player-stat-group";

    const heading = document.createElement("h5");
    heading.textContent = title;

    const grid = document.createElement("div");
    grid.className = "player-stat-grid";

    metrics.forEach(([label, value]) => {

        const item = document.createElement("div");
        item.className = "player-stat-item";

        const metricLabel = document.createElement("span");
        metricLabel.textContent = label;

        const metricValue = document.createElement("strong");
        metricValue.textContent = value;

        item.append(metricLabel, metricValue);
        grid.appendChild(item);
    });

    group.append(heading, grid);
    card.appendChild(group);
}


// =====================================
// DISPLAY OVERALL PLAYER STATISTICS
// =====================================

function displayPlayers(players) {

    const table =
        document.getElementById("playersTable");

    const resultCount =
        document.getElementById("playerResultsCount");


    table.replaceChildren();


    // Update visible player count.
    resultCount.textContent = players.length;


    if (!players.length) {

        const row = document.createElement("tr");

        const cell = document.createElement("td");

        cell.colSpan = 6;

        cell.className = "empty-row";

        cell.textContent =
            "No players match your search.";

        row.appendChild(cell);

        table.appendChild(row);

        return;
    }


    players.forEach(player => {

        const row = document.createElement("tr");


        const values = [

            player.name,

            player.role ?? "Not recorded",

            player.runs ?? 0,

            player.wickets ?? 0,

            player.strike_rate == null
                ? "—"
                : Number(player.strike_rate).toFixed(2),

            player.economy == null
                ? "—"
                : Number(player.economy).toFixed(2)

        ];


        values.forEach(value => {

            const cell = document.createElement("td");

            cell.textContent = value;

            row.appendChild(cell);

        });


        table.appendChild(row);

    });

}


// =====================================
// DISPLAY HIGHLIGHTS
// =====================================

function displayHighlights(highlights) {
    const container = document.getElementById("highlightsContainer");
    container.replaceChildren();

    if (!highlights.length) {
        const empty = document.createElement("div");
        empty.className = "highlights-empty-state";
        empty.textContent = "No highlights available for this match.";
        container.appendChild(empty);
        return;
    }

    const inningsGroups = new Map();
    let matchResult = null;

    highlights.forEach(highlight => {
        if (highlight.type === "Match Result") {
            matchResult = highlight;
            return;
        }

        const inningsNumber = Number(highlight.innings_number);

        if (!inningsGroups.has(inningsNumber)) {
            inningsGroups.set(inningsNumber, []);
        }

        inningsGroups.get(inningsNumber).push(highlight);
    });

    function createTimelineItem(highlight) {
        const type = String(highlight.type || "Unknown");
        const typeClass = type.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "");

        const item = document.createElement("article");
        item.className = `timeline-item timeline-${typeClass}`;

        const marker = document.createElement("div");
        marker.className = "timeline-marker";

        let markerText = "•";

        if (type === "Boundary") {
            markerText = /SIX/i.test(highlight.description) ? "6" : "4";
        } else if (type === "Wicket") {
            markerText = "W";
        } else if (type === "Milestone") {
            markerText = "★";
        } else if (type === "Hat-trick") {
            markerText = "3";
        } else if (type === "Maiden Over") {
            markerText = "0";
        } else if (type === "Expensive Over") {
            markerText = "!";
        } else if (type === "Partnership") {
            markerText = "↗";
        }

        marker.textContent = markerText;

        const card = document.createElement("div");
        card.className = "timeline-card";

        const label = document.createElement("span");
        label.className = "timeline-label";
        label.textContent = type;

        const description = document.createElement("p");
        description.className = "timeline-description";
        description.textContent = highlight.description;

        if (
            highlight.over_number !== null &&
            highlight.over_number !== undefined &&
            highlight.actual_delivery
        ) {
            const deliveryPosition = document.createElement("span");
            deliveryPosition.className = "timeline-delivery-position";

            const deliveryParts = String(highlight.actual_delivery).split(".");
            const deliveryNumber = deliveryParts.length === 2
                ? deliveryParts[1]
                : "";

            deliveryPosition.textContent = deliveryNumber
                ? `OVER ${highlight.over_number} · DELIVERY ${deliveryNumber}`
                : `OVER ${highlight.over_number}`;

            card.append(label, deliveryPosition, description);
        } else {
            card.append(label, description);
        }
        item.append(marker, card);

        return item;
    }

    inningsGroups.forEach((events, inningsNumber) => {
        const section = document.createElement("section");
        section.className = "innings-timeline";

        const heading = document.createElement("div");
        heading.className = "innings-timeline-heading";

        const title = document.createElement("h3");
        title.textContent = `INNINGS ${inningsNumber}`;

        const count = document.createElement("span");
        count.textContent = `${events.length} key moments`;

        heading.append(title, count);

        const timeline = document.createElement("div");
        timeline.className = "timeline-track";

        events.forEach(highlight => {
            timeline.appendChild(createTimelineItem(highlight));
        });

        section.append(heading, timeline);
        container.appendChild(section);
    });

    if (matchResult) {
        const resultCard = document.createElement("div");
        resultCard.className = "match-result-banner";

        const resultEyebrow = document.createElement("span");
        resultEyebrow.className = "match-result-eyebrow";
        resultEyebrow.textContent = "FINAL RESULT";

        const resultTitle = document.createElement("h3");
        resultTitle.textContent = "Match Result";

        const resultDescription = document.createElement("p");
        resultDescription.textContent = matchResult.description;

        resultCard.append(resultEyebrow, resultTitle, resultDescription);
        container.appendChild(resultCard);
    }
}


// =====================================
// INITIALIZE DASHBOARD
// =====================================

async function loadDashboard() {

    // Initialize search and sorting controls.
    initializePlayerControls();

    // Check backend connection.
    checkServerStatus();

    try {

        const [matches, players] = await Promise.all([

            loadMatches(),

            loadPlayers()

        ]);


        // Load highlights for the first match.
        if (matches.length > 0) {

            await loadHighlights(
                matches[0].match_id,
                `${matches[0].team1} vs ${matches[0].team2}`
            );

        } else {

            document.getElementById("totalHighlights").textContent = 0;

            document.getElementById("highlightsContainer").textContent =
                "No matches available.";

        }

    } catch (error) {

        console.error("Dashboard loading error:", error);

        document.getElementById("matchesContainer").textContent =
            "Unable to load matches.";

        document.getElementById("playersTable").textContent =
            "Unable to load players.";

        document.getElementById("highlightsContainer").textContent =
            "Dashboard data could not be loaded.";

    }

}


// =====================================
// START DASHBOARD
// =====================================

loadDashboard();
