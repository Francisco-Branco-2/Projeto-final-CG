#pragma once
#include <glm/glm.hpp>
#include <vector>

struct Vertice {
    glm::vec3 posicao;
    glm::vec3 normal;
    glm::vec2 uv;
    float sol = 1.f;
};

struct Terreno {
    std::vector<Vertice> vertices;
    std::vector<unsigned> indices;
    float passo = 1.f;
    int largura = 0, fundo = 0;
    // Fora da grelha devolve a altura do ponto mais próximo no limite.
    float getHeight(float x, float z) const;
};

// Com normaisCPU=false, preencher as normais na GPU antes de desenhar.
Terreno criarTerreno(const char *ficheiro, bool normaisCPU = true, bool descida = false);
