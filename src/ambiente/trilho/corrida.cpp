#include "ambiente/trilho/corrida.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Corrida::Corrida(double comprimento) : limite(comprimento) {
    if (!std::isfinite(limite) || limite <= 0.0)
        throw std::invalid_argument("Comprimento de corrida inválido");
}

void Corrida::reiniciar() {
    tempoDecorrido = 0.0;
    emCurso = false;
    concluida = false;
}

void Corrida::atualizar(double segundos, double distancia, bool avancar) {
    if (!std::isfinite(segundos) || segundos < 0.0 ||
        !std::isfinite(distancia) || distancia < 0.0)
        throw std::invalid_argument("Estado inválido da corrida");

    if (!concluida && !emCurso && avancar && distancia <= 1.0)
        emCurso = true;
    if (emCurso)
        tempoDecorrido += segundos;
    if (emCurso && distancia >= std::max(0.0, limite - 1.0))
        concluir();
}

void Corrida::concluir() {
    if (concluida) return;
    emCurso = false;
    concluida = true;
}

double Corrida::velocidadeKmH(double unidadesPorSegundo,
                              double metrosPorUnidade) {
    if (!std::isfinite(unidadesPorSegundo) ||
        !std::isfinite(metrosPorUnidade) || metrosPorUnidade <= 0.0)
        throw std::invalid_argument("Conversão de velocidade inválida");
    return unidadesPorSegundo * metrosPorUnidade * 3.6;
}
