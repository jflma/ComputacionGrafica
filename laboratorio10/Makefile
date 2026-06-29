CXX     = g++
TARGET  = boids

SRCS    = main.cpp boid.cpp hud.cpp
OBJS    = $(SRCS:.cpp=.o)

ifeq ($(OS),Windows_NT)
    MINGW   = C:/msys64/mingw64
    CXXFLAGS = -Wall -O2 -std=c++17 -I$(MINGW)/include
    LDFLAGS  = -L$(MINGW)/lib -lfreeglut -lopengl32 -lglu32 -mwindows
    RM       = del /Q
    EXE      = $(TARGET).exe
else
    CXXFLAGS = -Wall -O2 -std=c++17
    LDFLAGS  = -lGL -lGLU -lglut -lm
    RM       = rm -f
    EXE      = $(TARGET)
endif

all: $(EXE)

$(EXE): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS) $(TARGET).exe $(TARGET) 2>nul || true

.PHONY: all clean
