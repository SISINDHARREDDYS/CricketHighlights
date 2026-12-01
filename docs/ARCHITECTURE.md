# System Architecture

## 1. Introduction

The Cricket Highlights & Match Analytics Management System follows a client-server architecture.

The application consists of a web frontend, a C-based backend, an HTTP server, a CSV-based database, and specialized modules for cricket analytics and automatic highlight generation.

## 2. High-Level Architecture

```text
              USER
               |
               v
       WEB BROWSER
               |
               v
    FRONTEND (HTML/CSS/JS)
               |
          HTTP REQUEST
               |
               v
       CIVETWEB SERVER
               |
               v
        C BACKEND
               |
       +-------+--------+
       |       |        |
       v       v        v
    STORAGE  ANALYTICS HIGHLIGHTS
    MODULE    MODULE    ENGINE
       |       |        |
       +-------+--------+
               |
               v
        CSV DATABASE
               |
               v
       JSON RESPONSE
               |
               v
        WEB DASHBOARD
```

## 3. Frontend Layer

Location: `frontend/`

Files:

- `index.html`
- `style.css`
- `script.js`

Responsibilities:

- Display the cricket analytics dashboard.
- Show match information and results.
- Display player statistics.
- Provide player search and sorting functionality.
- Display automatically generated highlights.
- Communicate with backend API endpoints using JavaScript.
- Present JSON data in a user-friendly format.

## 4. HTTP Server Layer

Technology: CivetWeb

Main implementation: `backend/server.c`

Responsibilities:

- Start the HTTP server on port 8080.
- Serve frontend files from the `frontend/` directory.
- Register API request handlers.
- Process incoming HTTP requests.
- Return JSON responses to the frontend.

The server exposes five API endpoints:

| Endpoint | Purpose |
|---|---|
| `/api/health` | Backend health status |
| `/api/matches` | Match information |
| `/api/players` | Player information |
| `/api/player-stats` | Calculated player statistics |
| `/api/highlights` | Match highlights |

The highlights endpoint accepts a match ID as a query parameter.

Example:

`/api/highlights?match_id=1478910`

## 5. Backend Layer

Location: `backend/`

The backend is divided into independent modules.

### 5.1 Player Module

Files: `player.c`, `player.h`

Responsibilities:

- Initialize player records.
- Store player identifiers and names.
- Store player roles.
- Find players using their identifiers.
- Display player information.

### 5.2 Team Module

Files: `team.c`, `team.h`

Responsibilities:

- Initialize team records.
- Store team identifiers and names.
- Find teams using their identifiers.

### 5.3 Match Module

Files: `match.c`, `match.h`

Responsibilities:

- Store match information.
- Maintain participating team details.
- Store venue, date, result and tournament information.
- Find matches using their identifiers.

### 5.4 Match Records Module

Files: `match_records.c`, `match_records.h`

Responsibilities:

- Store dismissal records.
- Store dismissal fielder information.
- Store review records.
- Store replacement records.

### 5.5 Scoring Module

Files: `scoring.c`, `scoring.h`

Responsibilities:

- Process delivery records.
- Calculate innings totals.
- Calculate wickets.
- Count legal deliveries.
- Calculate extras.

### 5.6 Storage Module

Files: `storage.c`, `storage.h`

Responsibilities:

- Load historical CSV files.
- Populate the application database.
- Maintain records in memory.
- Handle CSV parsing.
- Provide database information to other modules.

The database is loaded during server startup.

### 5.7 Validation Module

Files: `validation.c`, `validation.h`

Responsibilities:

- Validate database records.
- Check unique identifiers.
- Verify relationships between records.
- Validate player roles.
- Detect inconsistent or invalid data.

### 5.8 Analytics Module

Files: `analytics.c`, `analytics.h`

Responsibilities:

- Calculate batting statistics.
- Calculate bowling statistics.
- Calculate fielding statistics.
- Calculate strike rates.
- Calculate bowling economy rates.
- Identify player performance information.

### 5.9 Highlights Engine

Files: `highlights.c`, `highlights.h`

Responsibilities:

- Generate boundary highlights.
- Identify wickets.
- Detect batting milestones.
- Detect hat-tricks.
- Identify maiden overs.
- Identify expensive overs.
- Calculate partnership milestones.
- Generate match-result highlights.

## 6. Database Layer

Storage format: CSV

Location: `data/historical_import/`

The database consists of ten CSV files:

1. `players.csv`
2. `player_roles.csv`
3. `teams.csv`
4. `matches.csv`
5. `match_players.csv`
6. `innings.csv`
7. `events.csv`
8. `dismissals.csv`
9. `dismissal_fielders.csv`
10. `reviews.csv`
11. `replacements.csv`

These files contain player, team, match, innings, delivery, dismissal, fielding, review and replacement information.

The backend loads these records into memory when the application starts.

## 7. Application Data Flow

### Step 1: Application Startup

The application starts through `server_main.c`.

### Step 2: Database Initialization

The storage module loads the historical CSV records.

### Step 3: Database Validation

The validation module checks the loaded records.

### Step 4: HTTP Server Initialization

CivetWeb starts and listens on port 8080.

### Step 5: Frontend Request

The browser sends an HTTP request to an API endpoint.

### Step 6: Backend Processing

The appropriate request handler accesses the database and invokes the required calculation or highlight-generation functions.

### Step 7: JSON Response

The backend converts the results into JSON.

### Step 8: Dashboard Rendering

JavaScript processes the response and updates the dashboard.

## 8. Testing Architecture

Location: `tests/`

The project contains separate C test programs for:

- Database validation.
- Cricket analytics.
- Complete batting, bowling and fielding verification.
- Automatic highlights generation.

Independent Python scripts are also used to validate imported historical data and compare calculated results against the original Cricsheet records.

## 9. Current Limitations

- Historical records are stored in CSV files rather than a relational database.
- The current application uses a read-only public dashboard.
- Administrative authentication has not yet been implemented.
- Public cloud deployment is pending.
- Production security hardening is still required.

## 10. Conclusion

The modular architecture separates data storage, validation, cricket calculations, highlight generation, HTTP communication and frontend presentation.

This structure makes the application easier to maintain, test, extend and prepare for future deployment.
