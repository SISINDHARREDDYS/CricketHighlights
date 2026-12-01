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

// Original player data received from backend.
let allPlayers = [];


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

    document.getElementById("totalPlayers").textContent =
        allPlayers.length;

    displayPlayers(allPlayers);

    return allPlayers;
}


// =====================================
// LOAD MATCH HIGHLIGHTS
// =====================================

async function loadHighlights(matchId) {

    const container =
        document.getElementById("highlightsContainer");

    container.textContent = "Loading highlights...";

    try {

        const data = await fetchAPI(
            `${API.highlights}?match_id=${encodeURIComponent(matchId)}`
        );

        const highlights = data.highlights;

        document.getElementById("totalHighlights").textContent =
            highlights.length;

        displayHighlights(highlights);

    } catch (error) {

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

        const button = document.createElement("button");

        button.textContent = "View Highlights";

        button.addEventListener("click", () => {

            loadHighlights(match.match_id);

        });

        card.append(
            title,
            date,
            venue,
            format,
            result,
            winner,
            button
        );

        container.appendChild(card);

    });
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


    // Search players while typing.
    searchInput.addEventListener("input", () => {

        applyPlayerFilters();

    });


    // Sort players when selection changes.
    sortSelect.addEventListener("change", () => {

        applyPlayerFilters();

    });


    // Reset search and sorting.
    resetButton.addEventListener("click", () => {

        searchInput.value = "";

        sortSelect.value = "default";

        applyPlayerFilters();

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
    let filteredPlayers = allPlayers.map(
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


    displayPlayers(resultPlayers);

}


// =====================================
// DISPLAY PLAYER STATISTICS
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

    const container =
        document.getElementById("highlightsContainer");

    container.replaceChildren();

    if (!highlights.length) {

        container.textContent = "No highlights available.";

        return;
    }

    highlights.forEach(highlight => {

        const card = document.createElement("div");

        card.className = "highlight-card";

        const description = document.createElement("h3");

        description.textContent = highlight.description;

        const details = document.createElement("p");

        details.textContent =
            `${highlight.type} | Innings ${highlight.innings_number}`;

        card.append(description, details);

        container.appendChild(card);

    });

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

            await loadHighlights(matches[0].match_id);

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
