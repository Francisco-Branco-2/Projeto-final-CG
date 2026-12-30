#include "ambiente/trilho/movimento.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Movimento::Movimento(double comprimento) : limite(comprimento) {
    if (!std::isfinite(limite) || limite <= 0.0)
        throw std::invalid_argument("Comprimento de percurso inválido");
}

void Movimento::reiniciar() {
    s = v = 0.0;
    emPausa = false;
    travagem = 0;
}

void Movimento::atualizar(double segundos, bool avancar, bool recuar) {
    if (emPausa || segundos <= 0.0 || !std::isfinite(segundos)) return;
    const int sentido = int(avancar) - int(recuar);
    // Travar até parar. É preciso largar a tecla e voltar a premir para inverter.
    if (sentido != travagem) travagem = 0;
    if (sentido * v < 0.0) travagem = sentido;

    constexpr double maxima = 14.0, maximaRecuo = 5.0;
    constexpr double aceleracao = 5.0, desaceleracao = 9.0;
    const bool travar = travagem != 0 || (avancar && recuar);
    double alvo = v; // Ao largar as teclas mantém a velocidade de cruzeiro.
    if (travar) alvo = 0.0;
    else if (avancar) alvo = maxima;
    else if (recuar) alvo = -maximaRecuo;

    // Integrar a fase acelerada e a fase uniforme separadamente, mesmo
    // quando se atinge a velocidade pretendida a meio de um fotograma.
    const double taxa = travar ? desaceleracao : aceleracao;
    const double tempo = std::abs(alvo - v) / taxa;
    const double duracao = std::min(segundos, tempo);
    const double nova = segundos >= tempo ? alvo : v + std::copysign(taxa * duracao, alvo - v);
    s += 0.5 * (v + nova) * duracao + nova * (segundos - duracao);
    v = nova;
    if (s <= 0.0 || s >= limite) {
        s = std::clamp(s, 0.0, limite);
        v = 0.0;
    }
}
