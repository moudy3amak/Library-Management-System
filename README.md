# Library Management System

A web-based Library Management System with an HTML, CSS, and JavaScript frontend, a C++17 HTTP backend, and MySQL 8.4 database.

## Features

### Book catalogue
- **Home** — project landing page.
- **Add Book** — add a book with title, author, category, and ISBN (staff roles).
- **View Books** — display the collection and each book's availability.
- **Search and Filter** — search by title, author, or ISBN and filter by category.
- **Sort Books** — sort by title (A–Z / Z–A), author (A–Z), or restore the default order.
- **Book Details** — display a selected book's information in a centered modal dialog.
- **Book Actions** — edit, delete, borrow, and return books, subject to role and reservation rules.
- **Reservations** — reserve an available book and cancel your own reservation. A book can have one active reservation at a time; another user cannot borrow or cancel it while it is reserved.

### Accounts, authentication, and roles
- **Register** — create a Member account.
- **Login and Logout** — authenticate with email and password; the frontend stores the session token and current user in browser local storage and sends the token with authenticated requests.
- **Profile** — view and update name, email, phone, bio, and password.
- **Role-based access** — supported roles are `Member`, `Librarian`, and `Admin`. Members have regular account access; Librarians can manage book records; Admins can also manage users.
- **User Management** — Admins can view registered users, change another user's role, and delete user accounts. An Admin cannot delete their own account.
- **Initial Admin** — configure `ADMIN_EMAIL` and `ADMIN_PASSWORD` in `.env`; the backend creates the initial Admin account if one does not already exist.

### Data and implementation notes
- Books and user accounts are stored in MySQL when the main backend is connected to the database.
- Active login sessions are kept in server memory and are cleared when the backend restarts; users must log in again.
- The browser uses `localStorage` to remember the current user and token between page loads. This does not make the server-side session persistent.
- Reservation ownership and protected operations are checked using the authenticated session.

## Technology Stack

- **Frontend:** HTML5, CSS3, JavaScript.
- **Backend:** C++17 HTTP server.
- **Database:** MySQL 8.4.
- **Build:** GNU Make and g++.
- **Deployment:** Docker and Docker Compose.
- **Testing:** C++ built-in unit tests, Python API tests, and GitHub Actions.

## Project Structure

```text
.
├── frontend/
│   ├── index.html
│   ├── add-book.html
│   ├── view_books.html
│   ├── login.html
│   ├── register.html
│   ├── profile.html
│   ├── users.html
│   ├── auth.js
│   ├── users.js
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
├── tests/
│   └── test_api.py
├── docs/
│   ├── deployment.md
│   ├── test-cases.md
│   ├── diagrams/
│   └── features/
├── .env.example
├── Dockerfile
├── docker-compose.yml
├── Makefile
└── README.md
```

### Backend variants

- `src/server.cpp` is the main C++17 backend used by Docker and the Makefile. It provides the book, authentication, profile, reservation, and admin user-management routes.
- `src/db_mysql.cpp` and `src/db_mysql.h` implement MySQL operations for books and user accounts.
- `src/server_new.cpp` is an older C++11-compatible Windows backend variant for older MinGW toolchains. It supports a narrower local book workflow and does not include the full Phase 2 feature set.

## Run with Docker Compose (recommended)

Docker Compose starts MySQL and the C++ backend. A local C++ compiler and local MySQL installation are not required.

1. Install and start Docker Desktop (Windows/macOS) or Docker Engine with the Compose plugin (Linux).
2. Copy `.env.example` to a file named `.env` in the project root.
3. Set strong values for `MYSQL_ROOT_PASSWORD`, `MYSQL_PASS`, and `ADMIN_PASSWORD`. Keep `.env` private and do not commit it.
4. From the project root, run:

   ```sh
   docker compose up --build -d
   ```

5. Open [http://localhost:8080](http://localhost:8080).
6. The initial administrator uses the `ADMIN_EMAIL` and `ADMIN_PASSWORD` values configured in `.env`.
7. Follow backend logs with:

   ```sh
   docker compose logs -f library-server
   ```

8. Stop the services with:

   ```sh
   docker compose down
   ```

MySQL data is kept in the named Docker volume. To remove the volume and permanently delete its data, run `docker compose down -v`.

Compose waits for the MySQL health check before starting the backend. The Compose configuration sets `MYSQL_REQUIRED=1`, so the backend exits if it cannot connect to MySQL.

For a different host port, set `PORT` in `.env` (for example, `PORT=9090`) and recreate the services.

## Local Build (without Docker)

The main backend requires:
- A C++17-compatible compiler.
- GNU Make.
- MySQL-compatible client development headers and libraries built for the same compiler toolchain.

Configure `MYSQL_HOST`, `MYSQL_PORT`, `MYSQL_USER`, `MYSQL_PASS`, and `MYSQL_DB`. Create the database first (for example, run `database/schema.sql` in MySQL Workbench as an administrator), and make sure the application account has the required database permissions.

Build and run:

```sh
make server
./build/server 8080
```

On Windows, run `build/server.exe 8080` after building.

### Older MinGW / C++11 compatibility server

For local testing with an older compiler, the separate compatibility backend can be built from the repository root:

```powershell
g++ -std=c++11 src/server_new.cpp -o library_server.exe -lws2_32
.\\library_server.exe
```

This variant keeps data in memory and does not provide the full feature set of the main C++17 backend. Use Docker Compose or the main backend for the complete Phase 2 implementation.

## Main API Endpoints

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/books?search=...&category=...` | List, search, and filter books |
| POST | `/api/books` | Add a book |
| PUT | `/api/books/{id}` | Edit a book |
| DELETE | `/api/books/{id}` | Delete a book |
| POST | `/api/books/{id}/toggle` | Borrow or return a book |
| POST | `/api/books/{id}/reserve` | Reserve an available book |
| POST | `/api/books/{id}/cancel-reservation` | Cancel your reservation |
| POST | `/api/auth/register` | Register a Member |
| POST | `/api/auth/login` | Log in and create a session |
| POST | `/api/auth/logout` | Log out and remove a session |
| GET | `/api/auth/me` | Get the authenticated user's account |
| GET | `/api/users/{id}/profile` | Get a user profile |
| PUT | `/api/users/{id}/profile` | Update a user profile |
| GET | `/api/admin/users` | List users (Admin only) |
| PUT | `/api/admin/users/{id}/role` | Change a user's role (Admin only) |
| DELETE | `/api/admin/users/{id}` | Delete a user (Admin only) |

## Testing and Continuous Integration

- **Built-in C++ unit tests:** run with `make test`.
- **API tests:** start the server, then run `python tests/test_api.py`. The tests cover registration, login/logout, profile permissions, role permissions, reservations, and borrow/return behavior.
- **GitHub Actions:** `.github/workflows/tests.yml` builds and starts the Docker Compose services and runs the API test suite on pushes and pull requests.

See [Test Cases](docs/test-cases.md) for the unit, API, and manual test scenarios.

## Documentation

- [Deployment Guide](docs/deployment.md)
- [Test Cases](docs/test-cases.md)
- [Sort Books Feature](docs/features/sort-books.md)
- [Book Details Feature](docs/features/book-details.md)
- [Register and Edit Profile Feature Notes](docs/features/register-and-edit-profile.md)
- [Sequence Diagrams](docs/diagrams/sequence-diagram.md)
- [Class Diagram](docs/diagrams/class-diagram.md)
- [Architecture Diagram](docs/diagrams/architecture.md)

## Development Notes

- Keep feature work on separate branches and submit Pull Requests for review and merging into `main`.
- Update this README when new features, tests, diagrams, or deployment changes are merged.
- Do not commit local `.env` files or database credentials.
