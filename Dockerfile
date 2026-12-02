# Use GCC 13 on Debian as the build and runtime environment.
FROM gcc:13-bookworm

# Set the project working directory.
WORKDIR /app

# Copy backend source code.
COPY backend ./backend

# Copy CivetWeb source and header files.
COPY third_party/civetweb/include ./third_party/civetweb/include
COPY third_party/civetweb/src/civetweb.c ./third_party/civetweb/src/civetweb.c

# Copy frontend website files.
COPY frontend ./frontend

# Copy historical cricket database.
COPY data/historical_import ./data/historical_import

# Compile the Cricket Highlights server.
RUN gcc -Wall -Wextra -Wpedantic \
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

# Document the default application port.
EXPOSE 8080

# Start the server.
CMD ["./cricket_server"]
