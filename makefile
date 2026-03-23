TARGET_EXEC := server
MAIN_CPP := server.cpp

SRC_DIRS := ./src
INCLUDE_DIRS := ./inc

CXX = g++
CXXFLAGS = -std=c++20 -I $(INCLUDE_DIRS)

all: server

server:
	echo "Building server executable..."
	$(CXX) $(CXXFLAGS) $(SRC_DIRS)/*.cpp $(MAIN_CPP) -o $(TARGET_EXEC)

client:
	echo "Building client executable..."
	$(CXX) $(CXXFLAGS) $(SRC_DIRS)/*.cpp $(MAIN_CPP) -o $(TARGET_EXEC)

clean:
	rm client server