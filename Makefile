CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2

ifeq ($(OS),Windows_NT)
    EXE := .exe
    LDFLAGS := -lws2_32
    MKDIR_BUILD = if not exist build mkdir build
    RM_BUILD = if exist build rmdir /s /q build
    RUN_SERVER = build\server.exe
else
    EXE :=
    LDFLAGS :=
    MKDIR_BUILD = mkdir -p build
    RM_BUILD = rm -rf build
    RUN_SERVER = ./build/server
endif

SERVER_BIN := build/server$(EXE)

.PHONY: all server test clean

all: server

server: $(SERVER_BIN)

$(SERVER_BIN): src/server.cpp
	$(MKDIR_BUILD)
	$(CXX) $(CXXFLAGS) src/server.cpp -o $(SERVER_BIN) $(LDFLAGS)

test: $(SERVER_BIN)
	$(RUN_SERVER) --test

clean:
	$(RM_BUILD)
