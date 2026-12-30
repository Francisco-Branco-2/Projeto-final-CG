#include "ambiente/trilho/spline.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
struct Segmento {
    glm::vec2 p0, p1, p2, p3;
    float u;
    float escala;
};

Segmento obterSegmento(const std::vector<glm::vec2> &pontos, float t) {
    if (!std::isfinite(t))
        throw std::invalid_argument("Parametro da spline invalido");

    const float escala = static_cast<float>(pontos.size() - 1);
    const float parametro = std::clamp(t, 0.f, 1.f) * escala;
    const std::size_t indice = std::min(
        static_cast<std::size_t>(parametro), pontos.size() - 2);
    const float u = parametro - static_cast<float>(indice);
    const std::size_t i0 = indice == 0 ? 0 : indice - 1;
    const std::size_t i3 = std::min(indice + 2, pontos.size() - 1);
    return {pontos[i0], pontos[indice], pontos[indice + 1], pontos[i3], u, escala};
}
}

Spline::Spline(std::vector<glm::vec2> pontosControlo)
    : pontos(std::move(pontosControlo)) {
    if (pontos.size() < 2)
        throw std::invalid_argument("A spline requer pelo menos dois pontos");
    for (const glm::vec2 &ponto : pontos) {
        if (!std::isfinite(ponto.x) || !std::isfinite(ponto.y))
            throw std::invalid_argument("Ponto de controlo invalido");
    }
}

glm::vec2 Spline::posicao(float t) const {
    const Segmento s = obterSegmento(pontos, t);
    const float u2 = s.u * s.u;
    const float u3 = u2 * s.u;
    return 0.5f * ((2.f * s.p1) +
                   (-s.p0 + s.p2) * s.u +
                   (2.f * s.p0 - 5.f * s.p1 + 4.f * s.p2 - s.p3) * u2 +
                   (-s.p0 + 3.f * s.p1 - 3.f * s.p2 + s.p3) * u3);
}

glm::vec2 Spline::tangente(float t) const {
    const Segmento s = obterSegmento(pontos, t);
    const float u2 = s.u * s.u;
    return 0.5f * s.escala *
           ((-s.p0 + s.p2) +
            2.f * (2.f * s.p0 - 5.f * s.p1 + 4.f * s.p2 - s.p3) * s.u +
            3.f * (-s.p0 + 3.f * s.p1 - 3.f * s.p2 + s.p3) * u2);
}
