CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2

MYSQL_INC := -I"C:/Program Files/MySQL/MySQL Server 8.0/include" # ADDED: path to MySQL C header files (mysql.h)
MYSQL_LIB := -L"C:/Program Files/MySQL/MySQL Server 8.0/lib" # ADDED: path to MySQL library folder (libmysql)
MYSQL_LIBS := -llibmysql # ADDED: link against MySQL C client library

ifeq ($(OS),Windows_NT)
    EXE := .exe
    LDFLAGS := -lws2_32 $(MYSQL_LIB) $(MYSQL_LIBS)
    MKDIR_BUILD = if not exist build mkdir build
    RM_BUILD = if exist build rmdir /s /q build
    RUN_SERVER = build\server.exe
else
    EXE :=
    LDFLAGS := $(MYSQL_LIB) $(MYSQL_LIBS)
    MKDIR_BUILD = mkdir -p build
    RM_BUILD = rm -rf build
    RUN_SERVER = ./build/server
endif

SERVER_BIN := build/server$(EXE)
SRCS := src/server.cpp src/db_mysql.cpp # ADDED: compile MySQL helper module alongside server.cpp

.PHONY: all server test clean

all: server

server: $(SERVER_BIN)

$(SERVER_BIN): $(SRCS) #CHANGED: depend on both server.cpp and db_mysql.cpp
	$(MKDIR_BUILD)
	$(CXX) $(CXXFLAGS) $(MYSQL_INC) $(SRCS) -o $(SERVER_BIN) $(LDFLAGS)

test: $(SERVER_BIN)
	$(RUN_SERVER) --test

clean:
	$(RM_BUILD)
