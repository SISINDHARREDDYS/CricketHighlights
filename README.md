# Cricket Highlights & Match Analytics Management System

A C-based cricket analytics application that processes historical cricket match data, calculates player and team statistics, and automatically generates important match highlights through a web-based dashboard.



## Live Demo

**Public Dashboard:** https://crickethighlights.onrender.com

The application is deployed on Render using Docker.

The live deployment includes:
- C-based backend server.
- HTML, CSS and JavaScript frontend.
- Historical cricket dataset.
- REST-style JSON APIs.
- HTTPS access.

## Project Overview

The Cricket Highlights & Match Analytics Management System provides an interactive dashboard for exploring cricket match information, player performances, score-related statistics, and automatically generated highlights.

The application uses a C backend with the CivetWeb HTTP server and an HTML, CSS, and JavaScript frontend.

Historical cricket data is stored in CSV files and processed by the backend to calculate statistics and generate highlights.

## Key Features

### Match Management
- Display historical cricket matches.
- View participating teams, match dates, venues, and results.
- Access match-related information through REST-style API endpoints.

### Player Analytics
- Display player information and playing roles.
- Calculate batting runs and strike rates.
- Calculate bowling wickets and economy rates.
- Calculate fielding statistics, including catches, run-outs, and stumpings.
- Search and sort player statistics.

### Automatic Highlights Generation
- Boundaries (fours and sixes).
- Wicket highlights.
- Batting milestones.
- Hat-tricks.
- Maiden overs.
- Expensive overs.
- Partnership milestones.
- Match results.

### Web Dashboard
- Interactive cricket analytics dashboard.
- Match summary cards.
- Player statistics table.
- Search and sorting controls.
- Match highlights display.
- Responsive layout for desktop, tablet, and mobile screens.

### Data Validation
- Player and team validation.
- Unique identifier checks.
- Match and innings consistency checks.
- Delivery and dismissal validation.
- Player role validation.

## Technologies Used

| Component | Technology |
|---|---|
| Backend | C |
| Compiler | GCC |
| HTTP Server | CivetWeb |
| Frontend | HTML5 |
| Styling | CSS3 |
| Client-side functionality | JavaScript |
| Data storage | CSV |
| Data source | Cricsheet |
| Development environment | Ubuntu Linux |

## Project Architecture

The application follows a client-server architecture.

1. The frontend displays the cricket analytics dashboard.
2. JavaScript sends HTTP requests to the C backend.
3. CivetWeb receives and processes API requests.
4. The backend reads the historical CSV database.
5. Analytics modules calculate cricket statistics.
6. The highlights engine generates match highlights.
7. The backend returns JSON responses.
8. The frontend displays the results.

## Project Structure

```text
CricketHighlights/
│
├── backend/
│   ├── server_main.c
│   ├── server.c
│   ├── server.h
│   ├── player.c
│   ├── player.h
│   ├── team.c
│   ├── team.h
│   ├── match.c
│   ├── match.h
│   ├── match_records.c
│   ├── match_records.h
│   ├── scoring.c
│   ├── scoring.h
│   ├── storage.c
│   ├── storage.h
│   ├── validation.c
│   ├── validation.h
│   ├── analytics.c
│   ├── analytics.h
│   ├── highlights.c
│   └── highlights.h
│
├── frontend/
│   ├── index.html
│   ├── style.css
│   └── script.js
│
├── data/
│   ├── historical_import/
│   └── source/
│
├── docs/
│
├── tests/
│   ├── test_database.c
│   ├── test_analytics.c
│   ├── test_all_analytics.c
│   └── test_highlights.c
│
├── tools/
│   ├── import_cricsheet.py
│   ├── validate_historical_import.py
│   └── other data inspection scripts
│
├── third_party/
│   └── civetweb/
│
├── backup/
│
└── README.md
```

## Dataset Information

The project uses historical men's T20 International cricket data obtained from Cricsheet.

Current imported dataset:

| Information | Count |
|---|---:|
| Teams | 4 |
| Matches | 12 |
| Players | 86 |
| Match-player records | 264 |
| Innings | 24 |
| Delivery records | 2,691 |
| Dismissals | 158 |
| Reviews | 22 |
| Replacements | 1 |

The dataset is stored in CSV format under:

`data/historical_import/`

## Requirements

- Ubuntu Linux or another compatible Linux environment.
- GCC compiler.
- Git.
- Python 3 for dataset preparation and validation tools.
- pthread and dynamic linking support.
- CivetWeb source files included in the project.

## Installation and Execution

### 1. Navigate to the project

```bash
cd ~/projects/CricketHighlights
```

### 2. Compile the C backend

```bash
gcc -Wall -Wextra -Wpedantic \
-DNO_SSL \
-Ibackend \
-Ithird_party/civetweb/include \
backend/server_main.c \
backend/server.c \
backend/player.c \
backend/team.c \
backend/match.c \
backend/match_records.c \
backend/scoring.c \
backend/storage.c \
backend/validation.c \
backend/analytics.c \
backend/highlights.c \
third_party/civetweb/src/civetweb.c \
-o cricket_server \
-pthread -ldl
```

### 3. Start the server

```bash
./cricket_server
```

The server loads and validates the historical database before starting the HTTP service.

### 4. Open the dashboard

Open a browser and visit:

`http://localhost:8080`

## API Documentation

The backend provides the following HTTP endpoints.

| Endpoint | Method | Description |
|---|---|---|
| `/api/health` | GET | Checks backend health |
| `/api/matches` | GET | Returns historical match information |
| `/api/players` | GET | Returns player information |
| `/api/player-stats` | GET | Returns calculated player statistics |
| `/api/highlights?match_id=1478910` | GET | Returns highlights for a selected match |

The API returns JSON responses.

## Testing

The project includes tests for database validation, scoring, batting, bowling, fielding, and automatic highlights generation.

Completed verification includes:

- Database validation.
- All 24 innings score calculations.
- Batting statistics for 86 players.
- Bowling statistics for 86 players.
- Fielding statistics across 12 matches.
- Extras and legal delivery validation.
- Partnership and milestone verification.
- Historical scorecard comparison against original Cricsheet JSON records.
- Highlights generation across all 12 matches.

Latest verification results:

| Test category | Result |
|---|---|
| Database validation | Passed |
| Innings score verification | 24/24 passed |
| Batting verification | 86/86 passed |
| Bowling verification | 86/86 passed |
| Fielding verification | 12/12 passed |
| Original scorecard verification | 24/24 passed |
| Partnership and milestone verification | 24/24 checks passed |
| Highlights generation | 12/12 matches passed |

## Data Source and Acknowledgement

Historical cricket data is sourced from Cricsheet.

Website: https://cricsheet.org/

The imported dataset is used for cricket statistics, match analysis, and highlights generation.

## Deployment Status

**Status: Successfully deployed and live.**

The application is publicly hosted on Render using Docker.

| Configuration | Details |
|---|---|
| Hosting platform | Render |
| Deployment method | Docker |
| Application URL | https://crickethighlights.onrender.com |
| Deployment region | Singapore |
| Backend | C with CivetWeb |
| Frontend | HTML, CSS and JavaScript |
| Health check | `/api/health` |
| HTTPS | Enabled |

### Deployment Notes

- Render automatically provides the application PORT environment variable.
- The backend supports configurable port selection.
- The Docker image includes the CivetWeb source dependencies.
- Historical CSV data is included in the deployment.
- The free hosting instance may spin down after inactivity, causing the first request to take longer.

### Security and Access Limitations

The current deployment is intended as a public, read-only demonstration.

- Anyone with the public URL can access the dashboard.
- Web-based administrative write operations are not implemented.
- Authentication and authorization are not yet implemented.
- The deployment should not be used for confidential data or unrestricted administrative operations.

## Future Enhancements

- Advanced deployment monitoring and reliability improvements.
- Administrative interface.
- Authentication and authorization.
- Additional cricket formats and datasets.
- Enhanced match comparison and player performance analytics.
- Improved historical data management.

## Project Summary

The Cricket Highlights & Match Analytics Management System demonstrates the use of C programming, modular software architecture, CSV-based data processing, HTTP communication, JSON APIs, cricket statistics, and frontend web technologies to build a complete cricket analytics application.
