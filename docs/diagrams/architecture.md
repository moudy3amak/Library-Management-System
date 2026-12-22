# System Architecture — Library Management System

The system has three tiers: a web browser, a C++17 HTTP server, and a MySQL database. The server and the database run as two Docker containers started by `docker-compose.yml`. The diagram is written in Mermaid. A rendered image is in `images/architecture.png`.

```mermaid
flowchart TB
    subgraph CLIENT["Client: web browser"]
        direction LR
        PAGES["HTML pages<br/>index, add-book, view_books,<br/>register, profile"]
        JS["JavaScript<br/>app.js, sort-books.js, book-details.js"]
        LS[("localStorage<br/>lms_current_user")]
        PAGES --- JS --- LS
    end

    subgraph SRV["Container: library-server (C++17), port 8080"]
        direction LR
        HTTP["HTTP server<br/>Winsock / POSIX sockets"]
        ROUTES["Request router<br/>books, auth, profile,<br/>reservation, static files"]
        MEM["In-memory stores<br/>books cache, users, sessions"]
        DBM["db_mysql module<br/>MySQL client library"]
        HTTP --> ROUTES
        ROUTES --> MEM
        ROUTES --> DBM
    end

    subgraph DB["Container: library-mysql (MySQL 8.4)"]
        direction LR
        TBL[("books table<br/>id, title, author, isbn,<br/>category, status, reserved_by")]
        VOL[("Volume<br/>library_mysql_data")]
        TBL --- VOL
    end

    JS <-->|"HTTP: pages and REST / JSON, port 8080"| HTTP
    DBM -- "MySQL protocol, port 3306 (internal network)" --> TBL
```

![Architecture diagram](images/architecture.png)

## Tiers

| Tier | Technology | Responsibility |
|---|---|---|
| Presentation | HTML, CSS, JavaScript (`frontend/`) | Pages, forms, book cards, search, sort, details, reserve buttons. Keeps the logged-in user in `localStorage` (`lms_current_user`). |
| Application | C++17 HTTP server (`src/server.cpp`) | Serves the pages, exposes a REST / JSON API, validates input, keeps users and sessions in memory. |
| Data | MySQL 8.4 (`library-mysql` container) | Stores the `books` table in the volume `library_mysql_data`. |

## API routes

| Method | Route | Purpose |
|---|---|---|
| POST | `/api/auth/register` | Register a user |
| POST | `/api/auth/login` | Log in and receive a session token |
| POST | `/api/auth/logout` | End a session |
| GET, PUT | `/api/users/{id}/profile` | Read or update a profile |
| GET | `/api/books?search=&category=` | List, search and filter books |
| POST | `/api/books` | Add a book |
| PUT | `/api/books/{id}` | Edit a book |
| DELETE | `/api/books/{id}` | Delete a book |
| POST | `/api/books/{id}/toggle` | Borrow or return a book |
| POST | `/api/books/{id}/reserve` | Reserve an available book |
| POST | `/api/books/{id}/cancel-reservation` | Cancel your reservation |
| GET | `/`, `/frontend/...` | Static pages and assets from `frontend/` |

## Data storage

- **Books** are saved in MySQL. The server loads them into memory at startup and writes every change back to the database.
- **Users and sessions** are kept only in memory, so they are lost when the server restarts.
- The `reserved_by` column is not in `database/schema.sql`. The server adds it automatically at startup in `db_init_schema()`.

## Deployment

1. `docker compose up --build -d` builds the server image and starts MySQL first.
2. MySQL runs its health check. The server container starts only after MySQL is healthy.
3. The server connects to MySQL on the internal Docker network (port 3306) and listens on port 8080.
4. The browser opens `http://localhost:8080`.

## Known limitations

- There is no login page yet. The login and logout API exist, but the frontend does not store or send the session token.
- Reserve and cancel identify the user by the id sent from the browser, not by a verified token.
- `src/server_new.cpp` is an older Windows variant that does not include the edit, delete and reservation routes.
