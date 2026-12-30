#include "ambiente/trilho/movimento.h"
#include <cmath>
#include <stdexcept>

namespace {
void exigir(bool condicao, const char *mensagem) {
    if (!condicao) throw std::runtime_error(mensagem);
}

bool perto(double a, double b, double tolerancia = 1e-8) {
    return std::abs(a - b) <= tolerancia;
}
}

int main() {
    Movimento movimento(1000.0);
    movimento.atualizar(10.0, true, false);
    exigir(perto(movimento.velocidade(), 6.5),
           "A velocidade para a frente nao respeita o limite");

    Movimento passosPequenos(1000.0);
    for (int i = 0; i < 600; ++i)
        passosPequenos.atualizar(1.0 / 60.0, true, false);
    exigir(perto(passosPequenos.velocidade(), movimento.velocidade()) &&
           perto(passosPequenos.distancia(), movimento.distancia()),
           "O movimento depende da frequencia de atualizacao");

    movimento.atualizar(1.0, false, false);
    exigir(perto(movimento.velocidade(), 6.25),
           "A bicicleta nao abrandou gradualmente ao largar as teclas");
    movimento.atualizar(1.0, false, true);
    exigir(perto(movimento.velocidade(), 2.75),
           "A travagem nao aplicou a desaceleracao esperada");

    movimento.alternarPausa();
    const double distanciaPausada = movimento.distancia();
    movimento.atualizar(1.0, true, false);
    exigir(perto(movimento.distancia(), distanciaPausada) &&
           perto(movimento.velocidade(), 2.75),
           "O movimento avancou durante a pausa");

    Movimento recuo(1000.0);
    recuo.atualizar(10.0, true, false);
    recuo.atualizar(2.0, false, true);
    recuo.atualizar(0.01, false, false);
    recuo.atualizar(5.0, false, true);
    exigir(perto(recuo.velocidade(), -1.5),
           "A velocidade de recuo nao respeita o limite");

    const double pontoSeguro = recuo.distancia() + 1.0;
    recuo.pararPorColisao(pontoSeguro);
    exigir(perto(recuo.distancia(), pontoSeguro) && perto(recuo.velocidade(), 0.0),
           "A colisao nao parou a bicicleta no ponto seguro");
}
