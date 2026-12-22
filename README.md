# Library Management System

A web-based Library Management System with an HTML, CSS, and JavaScript frontend, a C++17 HTTP backend, and a MySQL database for the book catalogue.

## Features currently available on `main`

### Book catalogue
- **Home** — project landing page.
- **Add Book** — add a book with its title, author, category, and ISBN.
- **View Books** — display the book collection.
- **Search and Filter** — search by title, author, or ISBN and filter by category.
- **Sort Books** — sort by title (A–Z / Z–A), author (A–Z), or restore the default order.
- **Book Details** — show a selected book's details in a centered dialog.
- **Book Actions** — edit, delete, borrow, and return books.
- **Reservations** — reserve an available book and cancel the reservation. A book can have one reservation at a time.

### User features
- **Register** — create a member account.
- **Edit Profile** — view and update a user's name, email, phone, bio, and optionally password.
- **Login and Logout API** — the backend provides registration, login, and logout endpoints. A dedicated login page and complete browser-side session-token integration are not currently included.
- **User roles** — registered accounts receive the default `Member` role. A full admin interface for managing users and changing roles is not currently included.

> **Implementation notes:** This README describes the code currently merged into `main`. The book catalogue is stored in MySQL when the main backend is connected to the database. User accounts and sessions are currently kept in server memory and are reset when the backend restarts. Reservation requests currently identify the user using the `user_id` supplied by the frontend; they are not yet authorized using a verified session token.

## Technology Stack

- **Frontend:** HTML5, CSS3, JavaScript.
- **Backend:** C++17 HTTP server.
- **Database:** MySQL 8.4.
- **Build:** GNU Make and g++.
- **Deployment:** Docker and Docker Compose.

## Project Structure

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
│   ├── db_mysql.cpp
│   └── db_mysql.h
├── database/
│   └── schema.sql
├── docs/
│   ├── deployment.md
│   ├── diagrams/
│   └── features/
├── Dockerfile
├── docker-compose.yml
├── Makefile
└── README.md
```

### Backend variants

- `src/server.cpp` is the main C++17 backend used by Docker and the Makefile. It contains the broader book, registration, profile, authentication, and reservation API routes.
- `src/db_mysql.cpp` and `src/db_mysql.h` provide MySQL database operations for the book catalogue.
- `src/server_new.cpp` is an older C++11-compatible Windows backend variant for older MinGW toolchains. It supports a narrower local book workflow and does not include all features of the main C++17 backend.

## Run with Docker Compose (recommended)

Docker Compose starts the MySQL database and the C++ backend. A local C++ compiler and local MySQL installation are not required.

1. Install and start Docker Desktop (Windows/macOS) or Docker Engine with the Compose plugin (Linux).
2. Copy `.env.example` to a file named `.env` in the project root.
3. Set strong values for `MYSQL_ROOT_PASSWORD` and `MYSQL_PASS` in `.env`. Do not commit `.env` to GitHub.
4. From the project root, run:

   ```sh
   docker compose up --build -d
   ```

5. Open [http://localhost:8080](http://localhost:8080).
6. Follow backend logs with:

   ```sh
   docker compose logs -f library-server
   ```

7. Stop the services with:

   ```sh
   docker compose down
   ```

The MySQL data is kept in the named Docker volume. To remove the volume and permanently delete its data as well, run `docker compose down -v`.

Compose waits for the MySQL health check before starting the backend. The Compose configuration sets `MYSQL_REQUIRED=1`, so the backend exits if it cannot connect to MySQL.

For a different host port, set `PORT` in `.env` (for example, `PORT=9090`) and recreate the services.

## Local Build (without Docker)

The main backend requires:
- A C++17-compatible compiler.
- GNU Make.
- MySQL-compatible client development headers and libraries built for the same compiler toolchain.

Configure `MYSQL_HOST`, `MYSQL_PORT`, `MYSQL_USER`, `MYSQL_PASS`, and `MYSQL_DB`. Create the database first (for example, by running `database/schema.sql` in MySQL Workbench as an administrator), and make sure the application account has the required database permissions.

Build and test:

```sh
make server
make test
```

Run on Linux/macOS:

```sh
./build/server 8080
```

Run on Windows:

```powershell
.\build\server.exe 8080
```

### Older MinGW / C++11 compatibility server

For local testing with an older compiler, the separate compatibility backend can be built from the repository root:

```powershell
g++ -std=c++11 src/server_new.cpp -o library_server.exe -lws2_32
.\library_server.exe
```

This variant keeps book data in memory, clears it when the server stops, and does not provide the full feature set of the main C++17 backend. Use Docker Compose or the main backend for the complete Phase 2 implementation.

## Main API Endpoints

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/books?search=...&category=...` | List, search, and filter books |
| POST | `/api/books` | Add a book |
| PUT | `/api/books/{id}` | Edit a book |
| DELETE | `/api/books/{id}` | Delete a book |
| POST | `/api/books/{id}/toggle` | Borrow or return a book |
| POST | `/api/books/{id}/reserve` | Reserve an available book |
| POST | `/api/books/{id}/cancel-reservation` | Cancel a reservation |
| POST | `/api/auth/register` | Register a member |
| POST | `/api/auth/login` | Log in and create a session |
| POST | `/api/auth/logout` | Log out and remove a session |
| GET | `/api/users/{id}/profile` | Get a user profile |
| PUT / PATCH | `/api/users/{id}/profile` | Update a user profile |

## Tests and GitHub Actions

Run the backend's built-in test suite with `make test` (or `build/server.exe --test` on Windows after building). The `.github/workflows/ci.yml` workflow installs the C++/MySQL build dependencies, compiles the backend, and runs `make test` on pushes and pull requests targeting `main`.

After CI succeeds on a push to `main`, the workflow can trigger a hosting provider deployment hook. To enable this step, configure the repository Actions secret `DEPLOY_WEBHOOK_URL` with the deploy-hook URL supplied by your hosting provider. Without that secret, tests still run but deployment is skipped. A green CI run alone is not proof of a live deployment.

## Documentation

- [Software Requirements Specification (SRS)](docs/requirements/SRS.md)
- [Phase 2 Project Backlog](docs/project/project-backlog.md)
- [Phase 2 Milestones](docs/project/milestones.md)
- [Scrum Meeting Notes Template](docs/project/scrum-meeting-notes-template.md)
- [Use Case Diagram](docs/diagrams/use-case-diagram.md)
- [Authentication Sequence Diagram](docs/diagrams/auth-sequence-diagram.md)
- [Deployment Guide](docs/deployment.md)
- [Register and Edit Profile Feature Notes](docs/features/register-and-edit-profile.md)
- [Sort Books Feature](docs/features/sort-books.md)
- [Book Details Feature](docs/features/book-details.md)
- [Sequence Diagrams](docs/diagrams/sequence-diagram.md)
- [Class Diagram](docs/diagrams/class-diagram.md)
- [Architecture Diagram](docs/diagrams/architecture.md)

## Development Notes

- Keep feature work on separate branches and submit Pull Requests for review and merging into `main`.
- Update this README when new features, tests, diagrams, or deployment changes are merged.
- Do not commit local `.env` files or database credentials.
