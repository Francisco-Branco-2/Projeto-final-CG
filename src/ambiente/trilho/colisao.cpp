#include "ambiente/trilho/colisao.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

bool colidiuComObstaculos(glm::vec2 inicio, glm::vec2 fim, float raioMovel,
                         const std::vector<ObstaculoCircular> &obstaculos) {
    if (!std::isfinite(inicio.x) || !std::isfinite(inicio.y) ||
        !std::isfinite(fim.x) || !std::isfinite(fim.y) ||
        !std::isfinite(raioMovel) || raioMovel < 0.f)
        throw std::invalid_argument("Dimensões inválidas para a colisão");

    const glm::vec2 movimento = fim - inicio;
    const float comprimentoQuadrado = glm::dot(movimento, movimento);
    for (const ObstaculoCircular &obstaculo : obstaculos) {
        if (!std::isfinite(obstaculo.centro.x) || !std::isfinite(obstaculo.centro.y) ||
            !std::isfinite(obstaculo.raio) || obstaculo.raio < 0.f)
            throw std::invalid_argument("Obstáculo inválido");

        const float raio = raioMovel + obstaculo.raio;
        const glm::vec2 desdeInicio = inicio - obstaculo.centro;
        const float inicioQuadrado = glm::dot(desdeInicio, desdeInicio);

        if (comprimentoQuadrado <= 1e-12f) {
            if (inicioQuadrado <= raio * raio) return true;
            continue;
        }

        if (inicioQuadrado <= raio * raio) {
            if (glm::dot(movimento, desdeInicio) < 0.f) return true;
            continue;
        }

        const float t = std::clamp(
            glm::dot(obstaculo.centro - inicio, movimento) / comprimentoQuadrado,
            0.f, 1.f);
        const glm::vec2 pontoMaisProximo = inicio + t * movimento;
        const glm::vec2 diferenca = pontoMaisProximo - obstaculo.centro;
        if (glm::dot(diferenca, diferenca) <= raio * raio) return true;
    }
    return false;
}
