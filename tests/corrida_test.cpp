#include "ambiente/trilho/corrida.h"
#include <cmath>
#include <stdexcept>

namespace {
void exigir(bool condicao, const char *mensagem) {
    if (!condicao) throw std::runtime_error(mensagem);
}
}

int main() {
    Corrida corrida(100.0);
    corrida.atualizar(1.0, 0.0, false);
    exigir(!corrida.iniciada(), "A corrida iniciou sem aceleracao");
    corrida.atualizar(1.0, 0.5, true);
    exigir(corrida.iniciada() && !corrida.finalizada(),
           "A corrida nao iniciou ao acelerar");
    corrida.atualizar(2.5, 99.0, true);
    exigir(std::abs(corrida.tempo() - 3.5) < 1e-8,
           "O cronometro da corrida nao contabilizou o tempo");
    corrida.atualizar(0.5, 100.0, true);
    exigir(corrida.finalizada(),
           "A corrida nao terminou ao atingir a chegada");
    exigir(std::abs(Corrida::velocidadeKmH(6.5) - 23.4) < 1e-8,
           "A conversao de unidades para km/h esta incorreta");
    corrida.reiniciar();
    exigir(!corrida.iniciada() && !corrida.finalizada() &&
           corrida.tempo() == 0.0,
           "Reiniciar nao repôs o estado da corrida");
}
