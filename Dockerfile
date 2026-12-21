# ---- Build Stage ----
FROM gcc:13 AS builder

WORKDIR /app
COPY Makefile ./
COPY src/server.cpp ./src/server.cpp

RUN mkdir -p build \
    && g++ -std=c++17 -Wall -Wextra -O2 src/server.cpp -o build/server \
    && ./build/server --test

# ---- Runtime Stage ----
FROM debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends curl \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --create-home --shell /usr/sbin/nologin appuser

WORKDIR /app
COPY --from=builder /app/build/server ./build/server
COPY frontend ./frontend

RUN chown -R appuser:appuser /app
USER appuser

EXPOSE 8080

HEALTHCHECK --interval=30s --timeout=5s --start-period=5s --retries=3 \
    CMD curl -fsS http://localhost:8080/ > /dev/null || exit 1

CMD ["./build/server", "8080"]
