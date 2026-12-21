# Library Management System

A C++17 HTTP backend and web frontend for managing library books. The book catalogue is persisted in MySQL. Registration and profile data remain in memory in this version and reset when the backend restarts.
A web-based Library Management System built with a C++ HTTP backend and an HTML, CSS, and JavaScript frontend. The repository contains the main C++17 backend, a C++11 Windows-compatible backend variant, and the current Phase 2 feature work.

## Current Features

The current frontend includes:

- **Home page** — project landing page.
- **Add Book** — add a book using its title, author, category, and ISBN.
- **View Books** — browse the collection.
- **Search and Filter** — search by title, author, or ISBN and filter by category.
- **Sort Books** — sort the displayed books by title (A–Z / Z–A) or author (A–Z), or restore the default order.
- **Book Details** — open a centered details dialog for a selected book.
- **Book Actions** — borrow/return, edit, and delete books.
- **Register and Edit Profile pages** — frontend pages and related feature work are present; backend support is provided by the main C++17 server.

> **Development status:** This README describes the repository as it currently exists on the `main` branch. Features and documentation may be updated as the team completes the remaining Phase 2 work. Login/Logout, User Management/Roles, and Book Reservation/Cancel Reservation should not be considered complete unless their implementation and tests are merged.

## Technology Stack

- **Frontend:** HTML5, CSS3, JavaScript.
- **Backend:** C++ HTTP server.
- **Build:** g++ and Make.
- **Optional container setup:** Docker and Docker Compose.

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
```text
.
├── frontend/
│   ├── index.html
│   ├── add-book.html
│   ├── view_books.html
│   ├── register.html
│   ├── profile.html
│   ├── app.js
│   ├── sort-books.js
│   ├── book-details.js
│   └── style.css
├── src/
│   ├── server.cpp
│   └── server_new.cpp
├── docs/
│   ├── deployment.md
│   ├── diagrams/
│   └── features/
├── Dockerfile
├── docker-compose.yml
├── Makefile
└── README.md
```

### Backend files

- `src/server.cpp` — main C++17 backend used by the Makefile and Docker setup. It contains the broader project API and built-in test suite.
- `src/server_new.cpp` — a separate C++11-compatible Windows backend variant for older MinGW compilers. It supports the book workflow used for local compatibility testing. It is not a replacement for all APIs in the main backend.

## Requirements

For the main backend:

- g++ with C++17 support (or a compatible C++17 compiler).
- GNU Make (optional if compiling manually).
- Docker Engine and Docker Compose (optional, for container deployment).

## Build and Run

Run commands from the repository root.

### Windows — main C++17 backend

Using MinGW g++ and Make:

```powershell
make server
```

Configure the local database connection with environment variables before running:

- `MYSQL_HOST` (default `127.0.0.1`)
- `MYSQL_PORT` (default `3306`)
- `MYSQL_USER` (default `library_app`)
- `MYSQL_PASS` (default empty)
- `MYSQL_DB` (default `library_db`)

Create the `library_db` database first (for example, by running `database/schema.sql` in MySQL Workbench as an administrator). The configured application account then needs permission to use that database and create/modify the `books` table. For a local development server, you may set `MYSQL_REQUIRED=1` to make the backend exit if MySQL cannot be reached. Without that setting, it falls back to sample books in memory; those fallback changes are not persistent.
.\build\server.exe 8080
```

Or compile directly:

```powershell
if (-not (Test-Path build)) { New-Item -ItemType Directory build | Out-Null }
g++ -std=c++17 -Wall -Wextra -O2 src/server.cpp -o build/server.exe -lws2_32
.\build\server.exe 8080
```

### Windows — older MinGW compiler (C++11 compatibility variant)

If the available compiler does not support the main C++17 backend, the compatibility server can be built from the repository root:

```powershell
g++ -std=c++11 src/server_new.cpp -o library_server.exe -lws2_32
.\library_server.exe
```

This compatibility variant is intended for local book-feature testing. It keeps its book data in memory, and the data is cleared when the server stops. Use the main C++17 backend for the broader project APIs.

### Linux / macOS

```sh
make server
./build/server 8080
```

Then open:

- Home: `http://localhost:8080/`
- Add Book: `http://localhost:8080/add-book.html`
- View Books: `http://localhost:8080/view_books.html`

Run:

The main backend includes a built-in test suite:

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
On Windows, if Make is unavailable:

```powershell
.\build\server.exe --test
```

## Main Book API Endpoints

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/books?search=...&category=...` | List, search, and filter books |
| POST | `/api/books` | Add a book |
| PUT | `/api/books/<id>` | Update a book |
| DELETE | `/api/books/<id>` | Delete a book |
| POST | `/api/books/<id>/toggle` | Borrow or return a book |

The main C++17 backend also contains the user-related API work documented in `docs/features/`.

## Documentation

- [Deployment Guide](docs/deployment.md)
- [Register and Edit Profile Feature Notes](docs/features/register-and-edit-profile.md)
- [Sequence Diagram](docs/diagrams/sequence-diagram.md)

- [Sort Books Feature](docs/features/sort-books.md)
- [Book Details Feature](docs/features/book-details.md)

## Data and Development Notes

- The current backend implementations use in-memory data for the documented local workflows; this is not evidence of persistent MySQL storage.
- The C++11 compatibility backend has a narrower feature set than the main C++17 backend.
- Keep feature work on separate branches and submit a Pull Request for review and merging into `main`.
- Update this README as the remaining team features, tests, diagrams, and deployment details are completed.
