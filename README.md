# Library Management System

A Library Management System with a unified single-file C++ backend (`src/server.cpp`) and a unified frontend (`frontend/`).

## Project Structure

- `src/server.cpp` — Complete single-file C++ HTTP server, book model, search/filter logic, JSON API, and built-in `--test` suite (POSIX sockets and Winsock2).
- `frontend/index.html` — Home page.
- `frontend/add-book.html` — Add Book form.
- `frontend/view_books.html` — Browse, search, filter, borrow/return, and delete books.
- `frontend/style.css` — Unified stylesheet shared across all pages.
- `frontend/app.js` — Unified client-side JavaScript for Add Book and View/Search Books.
- `Makefile` — Build and test targets.

## Build & Run

Requires a C++17 compiler (`g++`) and `make`:

```sh
make server
./build/server 8080
```

On Windows without `make` (MinGW `g++`):

```sh
mkdir build
g++ -std=c++17 -Wall -Wextra -O2 src/server.cpp -o build/server.exe -lws2_32
build\server.exe 8080
```

Then open `http://localhost:8080` in your browser.

## Book Browsing Features

The View Books page includes:
- **Sort Books:** sort the currently displayed collection by title (A–Z / Z–A) or author (A–Z), and restore the default order.
- **Book Details:** open a details dialog for a selected book showing its title, author, category, ISBN, availability, and book ID.

These are frontend features that use the book information already returned by the existing books API; they do not require new database tables or API endpoints.

See [Member 5 Feature Documentation](docs/member-5-features.md) for feature descriptions and test cases.

## Run Tests

```sh
make test
```

## API Endpoints

- `GET /api/books?search=...&category=...` — List or search/filter books.
- `POST /api/books` — Add a book (`{ "title", "author", "category", "isbn" }`).
- `POST /api/books/<id>/toggle` — Toggle a book between `Available` and `Borrowed`.
- `DELETE /api/books/<id>` — Remove a book from the collection.
