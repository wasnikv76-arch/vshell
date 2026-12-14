CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

SERVER = fsserver
CLIENT = fsclient

SERVER_SOURCES = src/server/fsserver.cpp src/filesystem/filesystem.cpp
CLIENT_SOURCES = src/client/fsclient.cpp

all: $(SERVER) $(CLIENT)

$(SERVER): $(SERVER_SOURCES)
	$(CXX) $(CXXFLAGS) $(SERVER_SOURCES) -o $(SERVER)

$(CLIENT): $(CLIENT_SOURCES)
	$(CXX) $(CXXFLAGS) $(CLIENT_SOURCES) -o $(CLIENT)

clean:
	rm -f $(SERVER) $(CLIENT) vshell

.PHONY: all clean
