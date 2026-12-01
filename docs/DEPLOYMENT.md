# Deployment Guide

## 1. Introduction

This document describes the planned deployment of the Cricket Highlights & Match Analytics Management System to a public hosting platform.

The initial deployment target is Render using Docker.

The objective is to make the dashboard accessible through a public HTTPS URL for demonstration and evaluation.

## 2. Current Deployment Status

| Component | Status |
|---|---|
| C backend | Implemented |
| HTML/CSS/JavaScript frontend | Implemented |
| Historical CSV database | Implemented |
| HTTP API | Implemented |
| Local dashboard | Tested |
| Docker configuration | Pending |
| GitHub repository setup | Pending |
| Public hosting | Pending |
| Public HTTPS URL | Pending |

## 3. Planned Deployment Architecture

The planned deployment flow is:

1. The source code is stored in a GitHub repository.
2. Render retrieves the project from GitHub.
3. Docker builds the C backend and packages the frontend and historical CSV files.
4. Render starts the application.
5. The C backend serves the dashboard and API.
6. Users access the application through the public HTTPS URL.

## 4. Deployment Requirements

Before deployment, the project must support:

- Reading the hosting platform's assigned port.
- Listening on the appropriate network interface.
- Loading CSV files included in the deployment image.
- Starting reliably in the hosting environment.
- Handling application shutdown appropriately.
- Serving frontend files and API responses through the same application.

## 5. Data Storage

The application currently uses CSV files.

The historical dataset is read by the backend during startup.

For the initial read-only demonstration, the CSV files can be packaged inside the Docker image.

The application must not depend on temporary runtime storage for its historical dataset.

## 6. Security Considerations

Before making the application publicly accessible:

- Confirm that no passwords, secrets, or private information are included in the repository.
- Keep the public dashboard read-only.
- Do not expose administrative write operations without authentication.
- Validate API query parameters.
- Review error responses.
- Use HTTPS through the hosting platform.
- Review server configuration and deployment logs.

## 7. Hosting Considerations

The initial hosting option is Render.

The free hosting tier may have limitations such as application inactivity, startup delays, resource restrictions, and ephemeral runtime storage.

The current historical CSV dataset should therefore be packaged with the application rather than relying on runtime files that may disappear.

Hosting availability, pricing, and resource limits must be checked before deployment.

## 8. Deployment Verification

After deployment, verify:

- The public dashboard loads successfully.
- The backend health endpoint responds.
- Historical matches are displayed.
- Player statistics are available.
- Search and sorting work.
- Match highlights load correctly.
- Invalid match IDs return appropriate errors.
- The application remains available after a restart.

## 9. Final Deployment Status

Deployment is not yet complete.

The public URL will be recorded here after successful hosting and verification.

## 10. Conclusion

Public deployment will make the Cricket Highlights & Match Analytics Management System accessible to reviewers without requiring them to install or run the application locally.
