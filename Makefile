CXXFLAGS = -O2 -std=c++17 -Wall -Wextra -Iinclude -MMD -MP
FONTES = src/main.cpp $(wildcard src/ambiente/*.cpp src/ambiente/terreno/*.cpp src/ambiente/trilho/*.cpp)
OBJETOS = $(FONTES:%.cpp=build/%.o)

.PHONY: terreno test-spline test-percurso
terreno: build/terreno
	./build/terreno

test-spline: build/spline-test
	./build/spline-test

test-percurso: build/percurso-test
	./build/percurso-test

build/spline-test: tests/spline_test.cpp src/ambiente/trilho/spline.cpp include/ambiente/trilho/spline.h
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) tests/spline_test.cpp src/ambiente/trilho/spline.cpp -o $@

build/percurso-test: tests/percurso_test.cpp src/ambiente/trilho/percurso.cpp src/ambiente/trilho/spline.cpp src/ambiente/terreno/terreno.cpp include/ambiente/trilho/percurso.h include/ambiente/trilho/spline.h include/ambiente/terreno/terreno.h
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) tests/percurso_test.cpp src/ambiente/trilho/percurso.cpp src/ambiente/trilho/spline.cpp src/ambiente/terreno/terreno.cpp -o $@

build/terreno: $(OBJETOS) | build/serra.pgm
	$(CXX) $(OBJETOS) -o $@ -lGLEW -lglfw -lGL

build/serra.pgm: assets/heightmaps/alpina.png
	mkdir -p build
	@if command -v magick >/dev/null 2>&1; then \
		magick $< -strip -depth 16 $@; \
	elif command -v convert >/dev/null 2>&1; then \
		convert $< -strip -depth 16 $@; \
	else \
		echo "ImageMagick is required (install ImageMagick with 'magick' or 'convert')." >&2; \
		exit 127; \
	fi

build/%.o: %.cpp Makefile
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

-include $(OBJETOS:.o=.d) build/spline-test.d build/percurso-test.d
