# Library Management System

A C++17 HTTP backend and web frontend for managing library books. The book catalogue is persisted in MySQL. Registration and profile data remain in memory in this version and reset when the backend restarts.

## Project structure

- `src/server.cpp` — HTTP server and API routes.
- `src/db_mysql.cpp` / `src/db_mysql.h` — MySQL client connection and book operations.
- `database/schema.sql` — book catalogue schema.
- `frontend/` — website pages and assets.
- `Dockerfile` / `docker-compose.yml` — portable container deployment with MySQL.
- `Makefile` — local C++ build.

## Easiest setup: Docker (Windows, macOS, or Linux)

This is the recommended way to run the project on another computer. Install Docker Desktop (Windows/macOS) or Docker Engine with the Compose plugin (Linux); a local C++ compiler and local MySQL installation are not required.

1. Copy `.env.example` to a new file named `.env` in the project root.
2. Change `MYSQL_ROOT_PASSWORD` and `MYSQL_PASS` in `.env` to strong passwords. Do not commit `.env` to GitHub.
3. Open a terminal in the project root and run:

   ```sh
   docker compose up --build -d
   ```

4. Open <http://localhost:8080>.
5. View logs with `docker compose logs -f library-server`.
6. Stop the application with `docker compose down`. The MySQL data remains in the named Docker volume. To also erase the database volume, use `docker compose down -v` (this permanently deletes its stored data).

Docker Compose starts MySQL, waits for its health check, and then starts the C++ backend. The backend is configured to fail startup rather than silently switch to temporary in-memory books if MySQL is unavailable.

To use another host port, set `PORT=9090` in `.env` and recreate the services.

## Local build (without Docker)

Install a C++17 compiler, GNU Make, and the MySQL/MariaDB client development package for the same compiler toolchain. The MySQL client headers and libraries must match the compiler architecture and ABI; MSVC libraries cannot be linked by MinGW/MSYS2 g++ and vice versa.

The Makefile detects `mysqlclient` or `mariadb` with `pkg-config`, then tries `mysql_config`. If your package is installed in a custom location, pass `MYSQL_CFLAGS` and `MYSQL_LIBS` explicitly.

Example for MSYS2 UCRT64 (install the UCRT64 MariaDB client development package and `pkgconf`/`make` in that environment):

```sh
make server
```

Configure the local database connection with environment variables before running:

- `MYSQL_HOST` (default `127.0.0.1`)
- `MYSQL_PORT` (default `3306`)
- `MYSQL_USER` (default `library_app`)
- `MYSQL_PASS` (default empty)
- `MYSQL_DB` (default `library_db`)

Create the `library_db` database first (for example, by running `database/schema.sql` in MySQL Workbench as an administrator). The configured application account then needs permission to use that database and create/modify the `books` table. For a local development server, you may set `MYSQL_REQUIRED=1` to make the backend exit if MySQL cannot be reached. Without that setting, it falls back to sample books in memory; those fallback changes are not persistent.

Run:

```sh
make test
./build/server 8080
```

On Windows, run `build/server.exe` instead of `./build/server`.

## Tests

`make test` runs the backend's built-in tests. Docker image creation also compiles the full MySQL-enabled backend and runs those tests during the image build.

## API endpoints

- `GET /api/books?search=...&category=...` — list/search/filter books.
- `POST /api/books` — add a book (`title`, `author`, `category`, `isbn`).
- `POST /api/books/<id>/toggle` — borrow/return a book.
- `DELETE /api/books/<id>` — delete a book.
- `POST /api/auth/register` — register a user (`full_name`, `email`, `password`, optional `phone`, `bio`).
- `GET /api/users/<id>/profile` — get a user profile.
- `PUT /api/users/<id>/profile` — update a profile, optionally changing the password.

## Current data-storage limitation

Books are stored in MySQL. User registration/profile records are currently stored in backend memory, not MySQL, and are reset when the backend restarts. A shared database for multiple users requires deploying the Compose stack (or equivalent backend and MySQL services) on a reachable host; running it locally on each person's computer creates separate databases.
