# Installation and Execution Guide

## 1. Introduction

This guide explains how to install, compile, configure and run the Cricket Highlights & Match Analytics Management System.

## 2. System Requirements

- Ubuntu Linux 24.04 or compatible Linux distribution.
- GCC compiler.
- Git.
- Python 3.
- pthread support.
- CivetWeb source code included in the repository.

## 3. Install Required Packages

Open a terminal and execute:

```bash
sudo apt update
sudo apt install build-essential gcc git python3
```

## 4. Obtain the Project

Clone the project repository:

```bash
git clone https://github.com/SISINDHARREDDYS/CricketHighlights.git
```

Navigate into the project:

```bash
cd CricketHighlights
```

The GitHub repository URL will be added after public repository creation.

## 5. Verify Project Files

Confirm that the following directories exist:

```bash
ls
```

Expected directories include:

- `backend/`
- `frontend/`
- `data/`
- `tests/`
- `tools/`
- `third_party/`

## 6. Compile the Backend

Run:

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

If compilation succeeds, the executable `cricket_server` will be created.

## 7. Start the Application

Run:

```bash
./cricket_server
```

The application will:

1. Initialize the database.
2. Load historical CSV records.
3. Validate database information.
4. Start the CivetWeb HTTP server.
5. Listen for requests on port 8080.

## 8. Open the Dashboard

Open a web browser and visit:

```text
http://localhost:8080
```

The Cricket Analytics Dashboard should appear.

## 9. Test Backend Health

Open another terminal and execute:

```bash
curl -i http://localhost:8080/api/health
```

A successful request should return HTTP status 200.

## 10. Test API Endpoints

### Matches

```bash
curl -s http://localhost:8080/api/matches
```

### Players

```bash
curl -s http://localhost:8080/api/players
```

### Player Statistics

```bash
curl -s http://localhost:8080/api/player-stats
```

### Match Highlights

```bash
curl -s "http://localhost:8080/api/highlights?match_id=1478910"
```

## 11. Stop the Application

In the terminal running the server, press:

```text
Ctrl + C
```

## 12. Troubleshooting

### Port 8080 is already in use

Check the process using the port:

```bash
sudo lsof -i :8080
```

Stop the existing server if necessary.

### Database loading fails

Verify that all eleven CSV files exist:

```bash
ls data/historical_import/
```

### Compilation fails

Check that GCC is installed:

```bash
gcc --version
```

Verify that the CivetWeb source files exist:

```bash
ls third_party/civetweb/src/
ls third_party/civetweb/include/
```

### Dashboard cannot connect to backend

Check that the server is running and visit:

```text
http://localhost:8080/api/health
```

## 13. Important Notes

- Start the server from the project root directory.
- Keep the `data/historical_import/` directory available.
- Keep the frontend files in the `frontend/` directory.
- Port 8080 must be available.
- The current setup is intended for local development and demonstration.
- Public deployment requires additional configuration and security review.
