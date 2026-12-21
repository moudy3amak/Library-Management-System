# Deployment Guide — Library Management System

Owned by **Member 2**. This guide explains how to build, verify, and deploy the Library Management System (`src/server.cpp` + `frontend/`) locally on Windows/Linux or in containers with Docker.

## Prerequisites

- **Local build:** A C++17 compiler (`g++` / MinGW-W64 on Windows) and optionally `make`.
- **Container deployment:** Docker Engine (with Compose plugin).

> **Important:** Always run the server binary from the **repository root directory** so it can locate the `frontend/` folder using relative paths.

---

## 1. Windows Deployment (MinGW `g++`)

```powershell
# From the project root
if (-not (Test-Path build)) { New-Item -ItemType Directory build | Out-Null }
g++ -std=c++17 -Wall -Wextra -O2 src/server.cpp -o build/server.exe -lws2_32

# Run backend unit tests
.\build\server.exe --test

# Start the server (default port 8080, or pass a custom port)
.\build\server.exe 8080
```

Open `http://localhost:8080` in your browser.

---

## 2. Linux / macOS Deployment

```sh
# Build and test with make
make server
make test

# Or compile directly
mkdir -p build
g++ -std=c++17 -Wall -Wextra -O2 src/server.cpp -o build/server
./build/server --test

# Start the server on port 8080 (or pass another port)
./build/server 8080
```

---

## 3. Docker Deployment

The `Dockerfile` uses a two-stage build:
1. **Builder (`gcc:13`):** Compiles `src/server.cpp` with `-std=c++17 -Wall -Wextra -O2` and runs `./build/server --test`.
2. **Runtime (`debian:bookworm-slim`):** Copies only the compiled binary and `frontend/`, runs as a non-root user (`appuser`), exposes port `8080`, and defines a `HEALTHCHECK`.

### Using Docker CLI

```sh
# Build image (runs tests during build)
docker build -t library-management-system:latest .

# Run detached on port 8080
docker run -d --name library-server -p 8080:8080 library-management-system:latest

# Check logs & health
docker logs library-server
docker ps

# Stop and remove container
docker stop library-server
docker rm library-server
```

### Using Docker Compose

```sh
# Build and start in background
docker compose up --build -d

# Override host port if 8080 is already taken
PORT=9090 docker compose up -d

# View logs / stop
docker compose logs -f
docker compose down
```

---

## 4. Verification Checklist

After starting the server, confirm:
- `GET /` returns HTTP `200 OK` (Home page).
- `GET /register.html` and `GET /profile.html` return HTTP `200 OK`.
- `GET /api/books` returns HTTP `200 OK` with JSON array of books.
- `GET /api/users/1/profile` returns HTTP `200 OK` for the seeded demo user (`alice@library.local`).

---

## 5. Notes & Troubleshooting

| Issue | Resolution |
| --- | --- |
| `Failed to bind to port 8080` | Another process is using port `8080`. Pass a different port (`./build/server 9090`) or set `PORT=9090` with Docker Compose. |
| Pages return `404 Not Found` | Ensure the working directory is the project root containing `frontend/`. |
| Data resets on restart | Currently `g_books` and `g_users` are stored in memory. Restarting the server or container reloads sample books and the seeded demo user (`alice@library.local` / `library123`). |
| Windows firewall prompt | Allow access on private networks when running `server.exe` for the first time. |
