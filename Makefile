.DEFAULT_GOAL := run
.DELETE_ON_ERROR:

CXXFLAGS ?= -O2 -Wall -Wextra
CPPFLAGS += -Iinclude
LDLIBS += -lGLEW -lglfw -lGL
FONTES := src/main.cpp $(wildcard src/ambiente/*.cpp src/ambiente/terreno/*.cpp src/ambiente/trilho/*.cpp)
OBJETOS := $(FONTES:%.cpp=build/%.o)
MAPA ?= assets/heightmaps/torre.pgm

.PHONY: run terreno all clean

run terreno: build/terreno | $(MAPA) assets/avatar/bicicleta.bin assets/avatar/ciclista.bin
	./build/terreno "$(MAPA)"

all: build/terreno

build/terreno: $(OBJETOS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

build/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

clean:
	$(RM) -r build

-include $(OBJETOS:.o=.d)
