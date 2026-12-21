CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

# Override MYSQL_CFLAGS / MYSQL_LIBS when your MySQL or MariaDB client
# development package is installed in a non-standard location.
MYSQL_CFLAGS ?= $(shell pkg-config --cflags mysqlclient 2>/dev/null || pkg-config --cflags mariadb 2>/dev/null || mysql_config --cflags 2>/dev/null)
MYSQL_LIBS ?= $(shell pkg-config --libs mysqlclient 2>/dev/null || pkg-config --libs mariadb 2>/dev/null || mysql_config --libs 2>/dev/null)

ifeq ($(OS),Windows_NT)
    EXE := .exe
    PLATFORM_LIBS := -lws2_32
    MKDIR_BUILD = if not exist build mkdir build
    RM_BUILD = if exist build rmdir /s /q build
    RUN_SERVER = build\\server.exe
else
    EXE :=
    PLATFORM_LIBS :=
    MKDIR_BUILD = mkdir -p build
    RM_BUILD = rm -rf build
    RUN_SERVER = ./build/server
endif

SERVER_BIN := build/server$(EXE)
SRCS := src/server.cpp src/db_mysql.cpp

.PHONY: all server test clean check-mysql
all: server

check-mysql:
	@if [ -z "$(strip $(MYSQL_CFLAGS))" ] || [ -z "$(strip $(MYSQL_LIBS))" ]; then \\
	  echo "MySQL client development files were not detected."; \\
	  echo "Install mysqlclient/MariaDB Connector-C development files, or set MYSQL_CFLAGS and MYSQL_LIBS."; \\
	  exit 1; \\
	fi

server: $(SERVER_BIN)

$(SERVER_BIN): $(SRCS)
	$(MKDIR_BUILD)
	$(CXX) $(CXXFLAGS) $(MYSQL_CFLAGS) $(SRCS) -o $(SERVER_BIN) $(PLATFORM_LIBS) $(MYSQL_LIBS)

test: $(SERVER_BIN)
	$(RUN_SERVER) --test

clean:
	$(RM_BUILD)
