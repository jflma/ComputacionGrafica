CXX      = g++
TARGET   = lluvia_billboard
SRC      = main.cpp

CXXFLAGS = -std=c++17 -O2 -Wall -DWIN32

GLUT_INC ?=
GLUT_LIB ?=
ifdef GLUT_INC
  CXXFLAGS += -I$(GLUT_INC)
endif

LIBS = -lopengl32 -lglu32 -lfreeglut

ifdef GLUT_LIB
  LIBS += -L$(GLUT_LIB)
endif

LDFLAGS  = -mwindows

all: $(TARGET).exe

$(TARGET).exe: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET).exe $(LDFLAGS) $(LIBS)
	@echo.
	@echo [OK] Compilacion exitosa: $(TARGET).exe

run: $(TARGET).exe
	.\$(TARGET).exe

debug: LDFLAGS =
debug: CXXFLAGS += -g -DDEBUG
debug: $(TARGET).exe

clean:
	@if exist $(TARGET).exe del /Q $(TARGET).exe
	@echo [OK] Limpieza completada.

.PHONY: all run debug clean
