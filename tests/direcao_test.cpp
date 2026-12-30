#include "ambiente/trilho/bicicleta.h"
#include <cmath>
#include <stdexcept>

namespace {
void exigir(bool condicao, const char *mensagem) {
    if (!condicao) throw std::runtime_error(mensagem);
}
}

int main() {
    Terreno terreno;
    terreno.largura = 21;
    terreno.fundo = 21;
    terreno.passo = 1.f;
    for (int z = -10; z <= 10; ++z) {
        for (int x = -10; x <= 10; ++x)
            terreno.vertices.push_back({
                {static_cast<float>(x), 0.f, static_cast<float>(z)},
                glm::vec3(0.f, 1.f, 0.f), glm::vec2(0.f)
            });
    }

    Percurso percurso;
    for (int i = 0; i <= 100; ++i)
        percurso.amostras.emplace_back(-5.f + 0.1f * i, 0.f, 0.f);
    const Navegacao navegacao(terreno, percurso);

    const PoseBicicleta centro = posicionarBicicleta(
        navegacao, terreno, 5.f, 0.f, 1.f, 0.2f);
    const glm::vec3 posicao(centro.modelo[3]);
    exigir(std::abs(posicao.x) < 1e-4f && std::abs(posicao.z) < 1e-4f,
           "A direção da roda alterou a posição da bicicleta no trilho");
    exigir(std::abs(posicao.y - terreno.getHeight(posicao.x, posicao.z) - 0.003f) < 1e-4f,
           "A bicicleta nao acompanha a altitude do terreno");

    const float direita = atualizarDirecaoRoda(0.f, false, true, 0.2);
    const float esquerda = atualizarDirecaoRoda(0.f, true, false, 0.2);
    exigir(direita < 0.f && esquerda > 0.f,
           "Os controlos de direcao da roda estao invertidos");
    exigir(std::abs(atualizarDirecaoRoda(direita, false, false, 1.0)) < 1e-4f,
           "A roda dianteira nao regressa ao centro ao largar as teclas");

    const float curvaEsquerda = atualizarDesvioLateral(0.f, 10.f, esquerda, 0.5);
    const float curvaDireita = atualizarDesvioLateral(0.f, 10.f, direita, 0.5);
    exigir(curvaEsquerda > 0.f && curvaDireita < 0.f,
           "A direção da roda nao curva a bicicleta para o lado correto");
    exigir(atualizarDesvioLateral(0.f, 0.f, esquerda, 0.5) == 0.f,
           "A bicicleta deslocou-se lateralmente quando estava parada");

    const PoseBicicleta poseEsquerda = posicionarBicicleta(
        navegacao, terreno, 5.f, 10.f, 1.f, 0.2f, curvaEsquerda, 0.1f);
    const PoseBicicleta poseDireita = posicionarBicicleta(
        navegacao, terreno, 5.f, 10.f, 1.f, 0.2f, curvaDireita, -0.1f);
    exigir(glm::vec3(poseEsquerda.modelo[3]).z < 0.f,
           "A posição da bicicleta nao curva para a esquerda");
    exigir(poseEsquerda.modelo[2].z < 0.f,
           "A orientação da bicicleta nao curva para a esquerda");
    exigir(glm::vec3(poseDireita.modelo[3]).z > 0.f,
           "A posição da bicicleta nao curva para a direita");
    exigir(poseDireita.modelo[2].z > 0.f,
           "A orientação da bicicleta nao curva para a direita");
}
