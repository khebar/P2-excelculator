CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -g

TARGET = excelculator

SRCS = main.cpp Cell.cpp FormulaEvaluator.cpp Spreadsheet.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) -lm

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
