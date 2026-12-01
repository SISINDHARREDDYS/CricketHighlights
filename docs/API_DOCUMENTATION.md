# API Documentation

## 1. Introduction

The Cricket Highlights & Match Analytics Management System provides HTTP API endpoints through its C backend using CivetWeb.

The APIs return JSON responses that are consumed by the frontend dashboard.

## 2. Base URL

Local development:

```text
http://localhost:8080
```

## 3. API Endpoints

| Endpoint | HTTP Method | Description |
|---|---|---|
| `/api/health` | GET | Backend health status |
| `/api/matches` | GET | Retrieve match information |
| `/api/players` | GET | Retrieve player information |
| `/api/player-stats` | GET | Retrieve calculated player statistics |
| `/api/highlights` | GET | Retrieve match highlights |

## 4. Health API

### Endpoint

```text
GET /api/health
```

### Purpose

Checks whether the backend server is responding.

### Example Request

```bash
curl -i http://localhost:8080/api/health
```

### Expected HTTP Status

`200 OK`

## 5. Matches API

### Endpoint

```text
GET /api/matches
```

### Purpose

Returns historical match information.

### Example Request

```bash
curl -s http://localhost:8080/api/matches
```

### Response Information

The response contains match records with information such as:

- Match ID.
- Team names.
- Match date.
- Venue.
- City.
- Overs.
- Result type.
- Winner.

## 6. Players API

### Endpoint

```text
GET /api/players
```

### Purpose

Returns player identifiers and names.

### Example Request

```bash
curl -s http://localhost:8080/api/players
```

### Response Information

Player records include:

- Player ID.
- Player name.

## 7. Player Statistics API

### Endpoint

```text
GET /api/player-stats
```

### Purpose

Returns calculated player statistics across the imported historical matches.

### Example Request

```bash
curl -s http://localhost:8080/api/player-stats
```

### Response Fields

| Field | Description |
|---|---|
| `player_id` | Unique player identifier |
| `name` | Player name |
| `role` | Player role |
| `runs` | Total batting runs |
| `wickets` | Total wickets credited to the bowler |
| `strike_rate` | Aggregate batting strike rate |
| `economy` | Aggregate bowling economy rate |

Strike rate is calculated as:

`(Total Runs / Balls Faced) × 100`

Bowling economy is calculated as:

`Runs Conceded / Overs Bowled`

When a player has no applicable batting or bowling data, the corresponding statistic may be returned as JSON `null`.

## 8. Highlights API

### Endpoint

```text
GET /api/highlights
```

### Required Query Parameter

`match_id`

### Example Request

```bash
curl -s "http://localhost:8080/api/highlights?match_id=1478910"
```

### Response Information

Each highlight contains:

| Field | Description |
|---|---|
| `highlight_id` | Unique highlight identifier within the generated result |
| `event_id` | Associated delivery event ID, or zero for match-level highlights |
| `innings_number` | Associated innings number |
| `player_id` | Associated player identifier, where applicable |
| `type` | Highlight category |
| `description` | Human-readable highlight description |

### Supported Highlight Types

- BOUNDARY
- WICKET_HIGHLIGHT
- MILESTONE
- HAT_TRICK
- MAIDEN_OVER
- EXPENSIVE_OVER
- PARTNERSHIP
- MATCH_RESULT

### Error Responses

The highlights API validates the supplied match ID.

| Condition | HTTP Status |
|---|---|
| Valid match ID | 200 OK |
| Missing or invalid match ID | 400 Bad Request |
| Unknown match ID | 404 Not Found |

## 9. HTTP Response Format

The API uses JSON for successful responses and error responses.

JSON allows the JavaScript frontend to process backend information and update the dashboard.

## 10. API Testing

The following commands can be used to test the endpoints:

```bash
curl -i http://localhost:8080/api/health

curl -s http://localhost:8080/api/matches

curl -s http://localhost:8080/api/players

curl -s http://localhost:8080/api/player-stats

curl -s "http://localhost:8080/api/highlights?match_id=1478910"
```

## 11. Current API Limitations

- The API currently provides read-only access to the dashboard data.
- Authentication and authorization have not yet been implemented.
- Administrative write operations are not currently exposed.
- Production deployment requires security configuration.

## 12. Conclusion

The API provides the communication layer between the frontend dashboard and the C backend.

It exposes match information, player information, calculated statistics, and automatically generated highlights through JSON responses.
