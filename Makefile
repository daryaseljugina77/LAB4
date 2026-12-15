CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -O2 -pthread

OBJ = main.o Task1.o Synchronization.o Task2.o Task3.o

main: $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o main

main.o: main.cpp Task1.h Task2.h Task3.h
	$(CXX) $(CXXFLAGS) -c main.cpp

Task1.o: Task1.cpp Task1.h Synchronization.h
	$(CXX) $(CXXFLAGS) -c Task1.cpp

Synchronization.o: Synchronization.cpp Synchronization.h
	$(CXX) $(CXXFLAGS) -c Synchronization.cpp

Task2.o: Task2.cpp Task2.h
	$(CXX) $(CXXFLAGS) -c Task2.cpp

Task3.o: Task3.cpp Task3.h
	$(CXX) $(CXXFLAGS) -c Task3.cpp

clean:
	rm -f $(OBJ) main

.PHONY: clean
