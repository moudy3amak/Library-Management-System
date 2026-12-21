# Library Management System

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

## Run Tests

The main backend includes a built-in test suite:

```sh
make test
```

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

Feature-specific documentation for Sort Books and Book Details will be added/updated as part of the Phase 2 documentation work.

## Data and Development Notes

- The current backend implementations use in-memory data for the documented local workflows; this is not evidence of persistent MySQL storage.
- The C++11 compatibility backend has a narrower feature set than the main C++17 backend.
- Keep feature work on separate branches and submit a Pull Request for review and merging into `main`.
- Update this README as the remaining team features, tests, diagrams, and deployment details are completed.
