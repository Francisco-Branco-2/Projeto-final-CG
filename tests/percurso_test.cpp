#include "ambiente/trilho/percurso.h"
#include <cmath>
#include <stdexcept>

namespace {
void exigir(bool condicao, const char *mensagem) {
    if (!condicao) throw std::runtime_error(mensagem);
}
}

int main() {
    Terreno terreno;
    terreno.largura = 5;
    terreno.fundo = 5;
    terreno.passo = 1.f;
    for (int z = -2; z <= 2; ++z) {
        for (int x = -2; x <= 2; ++x) {
            terreno.vertices.push_back({
                {static_cast<float>(x), static_cast<float>(x + 2 * z), static_cast<float>(z)},
                glm::vec3(0), glm::vec2(0)
            });
        }
    }

    const Percurso percurso = criarPercurso(terreno, 101);
    exigir(percurso.pontosControlo.size() >= 2, "Percurso sem pontos de controlo");
    exigir(percurso.amostras.size() == 101, "Quantidade de amostras incorreta");

    for (const glm::vec2 &ponto : percurso.pontosControlo) {
        exigir(ponto.x >= -2.f && ponto.x <= 2.f &&
               ponto.y >= -2.f && ponto.y <= 2.f,
               "Ponto de controlo fora dos limites do terreno");
    }
    for (const glm::vec3 &amostra : percurso.amostras) {
        exigir(amostra.x >= -2.f && amostra.x <= 2.f &&
               amostra.z >= -2.f && amostra.z <= 2.f,
               "Amostra fora dos limites do terreno");
        exigir(std::abs(amostra.y - (amostra.x + 2.f * amostra.z)) < 1e-5f,
               "Altitude da amostra nao corresponde ao terreno");
    }

    const MalhaPercurso malha = criarMalhaPercurso(terreno, percurso, 0.04f);
    exigir(malha.vertices.size() == percurso.amostras.size() * 2,
           "A malha nao tem dois vertices por amostra");
    exigir(malha.indices.size() == (percurso.amostras.size() - 1) * 6,
           "A malha nao tem dois triangulos entre amostras");
    for (const Vertice &vertice : malha.vertices) {
        exigir(vertice.posicao.x >= -2.f && vertice.posicao.x <= 2.f &&
               vertice.posicao.z >= -2.f && vertice.posicao.z <= 2.f,
               "Vertice da faixa fora dos limites do terreno");
        exigir(std::abs(vertice.posicao.y -
                        (vertice.posicao.x + 2.f * vertice.posicao.z + 0.15f)) < 1e-5f,
               "Vertice da faixa nao acompanha a altitude do terreno");
    }
    for (std::size_t i = 0; i < malha.indices.size(); i += 3) {
        const unsigned a = malha.indices[i];
        const unsigned b = malha.indices[i + 1];
        const unsigned c = malha.indices[i + 2];
        exigir(a < malha.vertices.size() && b < malha.vertices.size() &&
               c < malha.vertices.size(), "Indice invalido na malha do percurso");
        const glm::vec3 normal = glm::cross(
            malha.vertices[b].posicao - malha.vertices[a].posicao,
            malha.vertices[c].posicao - malha.vertices[a].posicao);
        exigir(normal.y > 0.f, "Triangulo do percurso orientado para baixo");
    }

    bool rejeitouAmostrasInsuficientes = false;
    try {
        criarPercurso(terreno, 1);
    } catch (const std::invalid_argument &) {
        rejeitouAmostrasInsuficientes = true;
    }
    exigir(rejeitouAmostrasInsuficientes, "Percurso aceitou menos de duas amostras");
}
