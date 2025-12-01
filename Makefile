CXX = g++
CXXFLAGS = -std=c++14 -Wall -Wextra -O2
LDFLAGS = -ldbghelp

SRCS = LockProfiler.cpp main.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = lock_profiler

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

test: $(TARGET)
	./$(TARGET)