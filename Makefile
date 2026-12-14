CXX = g++
CXXFLAGS = -std=c++11 -Wall -O2
TARGET = mini_redis

$(TARGET): main.cpp structures.h graph.h
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp

clean:
	rm -f $(TARGET)

.PHONY: clean
