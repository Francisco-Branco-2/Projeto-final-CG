#include "ambiente/trilho/colisao.h"
#include <stdexcept>

namespace {
void exigir(bool condicao, const char *mensagem) {
    if (!condicao) throw std::runtime_error(mensagem);
}
}

int main() {
    const std::vector<ObstaculoCircular> obstaculos = {{{2.f, 0.f}, 0.5f}};

    exigir(colidiuComObstaculos({0.f, 0.f}, {4.f, 0.f}, 0.5f, obstaculos),
           "Nao detetou a interseccao entre o movimento e o obstaculo");
    exigir(!colidiuComObstaculos({0.f, 2.f}, {4.f, 2.f}, 0.5f, obstaculos),
           "Detetou uma colisao fora do alcance do obstaculo");
    exigir(!colidiuComObstaculos({2.25f, 0.f}, {3.f, 0.f}, 0.5f, obstaculos),
           "Impediu a bicicleta de se afastar de um obstaculo");
    exigir(colidiuComObstaculos({2.25f, 0.f}, {2.1f, 0.f}, 0.5f, obstaculos),
           "Nao detetou o movimento para dentro de um obstaculo");

    return 0;
}
