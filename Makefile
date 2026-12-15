# Build the simulator:   make        Run it:   make run      Clean:   make clean
CXX      = clang++
CXXFLAGS = -std=c++11 -O2 -Wall
SRC      = $(wildcard src/*.cpp)
TARGET   = EcoWeatherSim

UNAME := $(shell uname)
ifeq ($(UNAME), Darwin)                 # macOS
    LIBS = -framework OpenGL -framework GLUT
else                                    # Linux (needs freeglut3-dev)
    CXX  = g++
    LIBS = -lglut -lGLU -lGL
endif

$(TARGET): $(SRC) src/*.h
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
