CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall

tetris: tetris.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

clean:
	rm -f tetris

.PHONY: clean
