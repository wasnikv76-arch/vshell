CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

TARGET = vshell
SOURCES = src/main.cpp src/filesystem/filesystem.cpp

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
