#include "ambiente/trilho/spline.h"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
void exigir(bool condicao, const char *mensagem) {
    if (!condicao) throw std::runtime_error(mensagem);
}

bool perto(glm::vec2 a, glm::vec2 b, float tolerancia = 1e-4f) {
    return glm::length(a - b) < tolerancia;
}
}

int main() {
    const glm::vec2 p0(0.f, 0.f), p1(1.f, 2.f);
    const glm::vec2 p2(4.f, 1.f), p3(5.f, 5.f);
    Spline spline({p0, p1, p2, p3});

    exigir(perto(spline.posicao(0.f), p0), "Inicio da spline incorreto");
    exigir(perto(spline.posicao(1.f / 3.f), p1), "Spline nao passa pelo segundo ponto");
    exigir(perto(spline.posicao(2.f / 3.f), p2), "Spline nao passa pelo terceiro ponto");
    exigir(perto(spline.posicao(1.f), p3), "Fim da spline incorreto");
    exigir(perto(spline.posicao(-1.f), p0), "Parametro abaixo do intervalo nao foi limitado");
    exigir(perto(spline.posicao(2.f), p3), "Parametro acima do intervalo nao foi limitado");

    const glm::vec2 antes = spline.tangente(1.f / 3.f - 1e-6f);
    const glm::vec2 depois = spline.tangente(1.f / 3.f + 1e-6f);
    exigir(perto(antes, depois, 1e-3f), "Tangente nao e continua na juncao");

    bool rejeitouPontosInsuficientes = false;
    try {
        Spline invalida({p0});
    } catch (const std::invalid_argument &) {
        rejeitouPontosInsuficientes = true;
    }
    exigir(rejeitouPontosInsuficientes, "Spline aceitou menos de dois pontos");

    bool rejeitouParametroNaoFinito = false;
    try {
        spline.posicao(std::numeric_limits<float>::quiet_NaN());
    } catch (const std::invalid_argument &) {
        rejeitouParametroNaoFinito = true;
    }
    exigir(rejeitouParametroNaoFinito, "Spline aceitou parametro nao finito");
}
