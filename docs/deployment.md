# Deployment Guide

## Recommended: Docker Compose

Docker Compose is the portable deployment path for Windows, macOS, and Linux. Users need Docker Desktop or Docker Engine with the Compose plugin; they do not need to install a local C++ compiler, MySQL Server, or MySQL client development headers.

1. Copy `.env.example` to `.env`.
2. Set unique strong values for `MYSQL_ROOT_PASSWORD` and `MYSQL_PASS`.
3. From the repository root, run `docker compose up --build -d`.
4. Open `http://localhost:8080`.
5. Inspect the application with `docker compose logs -f library-server`.
6. Stop services with `docker compose down`. The named MySQL volume preserves data. `docker compose down -v` also deletes that volume and its data.

Compose waits for the MySQL health check before starting the backend. The backend receives `MYSQL_REQUIRED=1`, so a database connection failure causes startup to fail rather than silently using in-memory sample books.

## Local build

A local build requires a C++17 compiler, GNU Make, and MySQL-compatible client development headers/libraries built for the same compiler toolchain. The Makefile discovers `mysqlclient` or `mariadb` using `pkg-config`, or `mysql_config`. Do not mix MSVC libraries with MinGW/MSYS2 g++.

Set `MYSQL_HOST`, `MYSQL_PORT`, `MYSQL_USER`, `MYSQL_PASS`, and `MYSQL_DB` for the local database. Create the configured database first (for example, run `database/schema.sql` in MySQL Workbench as an administrator); the application account needs privileges on that database and its tables. Then run `make server`, `make test`, and `./build/server 8080` (on Windows, `build/server.exe 8080`).

## Data and deployment notes

- MySQL stores the book catalogue.
- User accounts and profiles are still stored in memory and reset when the backend restarts.
- Each local installation has its own database. To share one catalogue between users, host the backend and MySQL on a server and allow clients to reach the backend over the network. Do not expose MySQL directly to the public internet.
- `.env` contains secrets and is excluded from Git.
