#pragma once
#include "ambiente/trilho/percurso.h"

struct Vista {
    glm::vec3 olho, alvo;
};

class Navegacao {
public:
    Navegacao(const Terreno &terreno, const Percurso &percurso);
    float comprimento() const;
    glm::vec3 posicao(float distancia) const;
    Vista vista(float distancia, float velocidade, bool bobbing) const;

private:
    // Distância acumulada em 3D desde a primeira amostra do trilho.
    std::vector<glm::vec3> pontos;
    std::vector<double> distancias;
};
