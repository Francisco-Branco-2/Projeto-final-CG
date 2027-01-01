.DEFAULT_GOAL := run
.DELETE_ON_ERROR:

CXXFLAGS ?= -O2 -Wall -Wextra
CPPFLAGS += -Iinclude
LDLIBS += -lGLEW -lglfw -lGL
FONTES := src/main.cpp $(wildcard src/ambiente/*.cpp src/ambiente/terreno/*.cpp src/ambiente/trilho/*.cpp)
OBJETOS := $(FONTES:%.cpp=build/%.o)
MAPA ?= assets/heightmaps/torre.pgm

.PHONY: run terreno all clean test-movimento test-direcao test-colisao test-corrida

run terreno: build/terreno | $(MAPA) assets/avatar/bicicleta.bin assets/avatar/ciclista.bin
	./build/terreno "$(MAPA)"

all: build/terreno

test-movimento: build/movimento-test
	./build/movimento-test

test-direcao: build/direcao-test
	./build/direcao-test

test-colisao: build/colisao-test
	./build/colisao-test

test-corrida: build/corrida-test
	./build/corrida-test

build/corrida-test: tests/corrida_test.cpp src/ambiente/trilho/corrida.cpp include/ambiente/trilho/corrida.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP $(filter %.cpp,$^) -o $@

build/colisao-test: tests/colisao_test.cpp src/ambiente/trilho/colisao.cpp include/ambiente/trilho/colisao.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP $(filter %.cpp,$^) -o $@

build/movimento-test: tests/movimento_test.cpp src/ambiente/trilho/movimento.cpp include/ambiente/trilho/movimento.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP $(filter %.cpp,$^) -o $@

build/direcao-test: tests/direcao_test.cpp src/ambiente/trilho/bicicleta.cpp src/ambiente/trilho/navegacao.cpp src/ambiente/trilho/percurso.cpp src/ambiente/trilho/spline.cpp src/ambiente/terreno/terreno.cpp include/ambiente/trilho/bicicleta.h include/ambiente/trilho/navegacao.h include/ambiente/trilho/percurso.h include/ambiente/trilho/spline.h include/ambiente/terreno/terreno.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP $(filter %.cpp,$^) -o $@

build/terreno: $(OBJETOS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

build/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

clean:
	$(RM) -r build

-include $(OBJETOS:.o=.d) build/movimento-test.d build/direcao-test.d build/colisao-test.d build/corrida-test.d
