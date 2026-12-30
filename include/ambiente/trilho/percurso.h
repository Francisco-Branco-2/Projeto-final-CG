#pragma once
#include "ambiente/terreno/terreno.h"
#include <glm/glm.hpp>
#include <vector>

struct Percurso {
    std::vector<glm::vec2> pontosControlo;
    std::vector<glm::vec3> amostras;
};

struct MalhaPercurso {
    std::vector<Vertice> vertices;
    std::vector<unsigned> indices;
};

Percurso criarPercurso(const Terreno &terreno, unsigned quantidadeAmostras = 1200);
// A altura adicional é uma pequena margem vertical contra z-fighting.
// As faces da faixa seguem as diagonais da grelha do terreno.
MalhaPercurso criarMalhaPercurso(const Terreno &terreno, const Percurso &percurso,
                                 float largura = 0.8f, float elevacao = 0.003f);

void moldarEncosta(Terreno &t);
