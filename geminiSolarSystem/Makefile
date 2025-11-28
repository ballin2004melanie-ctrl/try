CXX=g++
CXXFLAGS=-O2 -std=c++17 -fopenmp
LDFLAGS=-lgdi32 -luser32

SRC=main.cpp renderer.cpp scene.cpp
OBJ=$(SRC:.cpp=.o)
EXE=solar.exe

.PHONY: all run clean kill

all: $(EXE)

$(EXE): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(EXE)
	./$(EXE)

kill:
	-taskkill /IM solar.exe /F

clean:
	rm -f $(OBJ) $(EXE)
