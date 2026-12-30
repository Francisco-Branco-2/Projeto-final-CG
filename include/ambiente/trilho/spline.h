#pragma once
#include <glm/glm.hpp>
#include <vector>

class Spline {
public:
    explicit Spline(std::vector<glm::vec2> pontosControlo);

    // t percorre a curva entre 0 e 1; valores fora do intervalo são limitados.
    glm::vec2 posicao(float t) const;
    glm::vec2 tangente(float t) const;

private:
    std::vector<glm::vec2> pontos;
};
