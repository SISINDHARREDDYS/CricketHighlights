# Deployment Guide

## 1. Introduction

This document describes the deployment of the Cricket Highlights & Match Analytics Management System to Render using Docker.

The application is publicly accessible through HTTPS for demonstration and evaluation.

## 2. Current Deployment Status

| Component | Status |
|---|---|
| C backend | Implemented |
| HTML/CSS/JavaScript frontend | Implemented |
| Historical CSV database | Included |
| HTTP REST-style API | Implemented |
| Local dashboard | Tested |
| Docker configuration | Completed |
| GitHub repository | Configured |
| Render hosting | Successfully deployed |
| Public HTTPS URL | Live |
| Health check | Configured |

## 3. Deployment Architecture

The deployment follows this process:

1. Source code is maintained in a GitHub repository.
2. Render retrieves the project from GitHub.
3. Docker builds the C backend and packages the frontend and historical CSV files.
4. Render starts the application using the Docker image.
5. The C backend serves frontend files and API responses through CivetWeb.
6. Users access the dashboard through the public HTTPS URL.

## 4. Hosting Configuration

| Configuration | Value |
|---|---|
| Hosting platform | Render |
| Service name | CricketHighlights |
| Deployment method | Docker |
| Repository branch | main |
| Deployment region | Singapore |
| Docker build context | Project root |
| Dockerfile | Dockerfile |
| Application port | Render-provided PORT |
| Health check path | /api/health |
| Instance plan | Free |
| Public URL | https://crickethighlights.onrender.com |

Render terminates HTTPS at its hosting proxy and forwards requests to the application.

The backend supports the PORT environment variable supplied by Render.

## 5. Data Storage

The application uses CSV files for historical cricket data.

The imported dataset is packaged inside the Docker image under:

`data/historical_import/`

The backend loads the historical data during startup.

The initial deployment is intended for read-only access to historical cricket information.

## 6. Security Considerations

The current deployment is a public demonstration.

- Anyone with the public URL can access the dashboard.
- The public dashboard is intended for read-only use.
- Web-based administrative write operations are not implemented.
- Authentication and authorization are not yet implemented.
- No passwords, secrets, or private information should be committed to the repository.
- Administrative write operations must not be exposed without appropriate authentication and authorization.
- HTTPS is provided through the hosting platform.

## 7. Hosting Considerations

The application uses the Render free hosting plan.

The free instance may spin down after a period of inactivity. Consequently, the first request after inactivity may take longer while the service starts.

The historical CSV dataset is packaged inside the Docker image so the application does not depend on temporary runtime storage for its source data.

## 8. Deployment Verification

The following checks have been performed or are part of final verification:

| Verification | Status |
|---|---|
| Render deployment | Successful |
| Public dashboard loads | Verified |
| Backend connection indicator | Verified |
| Match list displays | Verified |
| Match selection | Verified |
| Player statistics | Verified |
| Player search and sorting | User-tested |
| Highlights timeline | Awaiting final confirmation |
| API endpoint verification | Ongoing |
| Invalid match ID handling | Previously tested locally |

The backend health endpoint is:

`https://crickethighlights.onrender.com/api/health`

Other available endpoints include:

- `/api/matches`
- `/api/players`
- `/api/player-stats`
- `/api/highlights?match_id=1478910`

## 9. Public Application URL

**Cricket Highlights Dashboard**

https://crickethighlights.onrender.com

The application is publicly accessible and can be used for project demonstrations and evaluation.

## 10. Conclusion

The Cricket Highlights & Match Analytics Management System has been successfully deployed using Docker on Render.

The deployment makes the C-based backend, historical cricket database, REST-style APIs, and web dashboard accessible through a public HTTPS URL.

The current deployment is intended for demonstration purposes. Additional security measures, including authentication and authorization for administrative operations, would be required before introducing write functionality.
