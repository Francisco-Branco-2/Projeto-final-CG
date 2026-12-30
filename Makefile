CXXFLAGS = -O2 -std=c++17 -Wall -Wextra -Iinclude -MMD -MP
FONTES = src/main.cpp $(wildcard src/ambiente/*.cpp src/ambiente/terreno/*.cpp)
OBJETOS = $(FONTES:%.cpp=build/%.o)

.PHONY: terreno
terreno: build/terreno
	./build/terreno

build/terreno: $(OBJETOS) | build/serra.pgm
	$(CXX) $(OBJETOS) -o $@ -lGLEW -lglfw -lGL

build/serra.pgm: assets/heightmaps/alpina.png
	mkdir -p build
	magick $< -strip -depth 16 $@

build/%.o: %.cpp Makefile
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

-include $(OBJETOS:.o=.d)
