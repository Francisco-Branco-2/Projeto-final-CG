#include "ambiente/trilho/bicicleta.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

PoseBicicleta posicionarBicicleta(const Navegacao &nav, const Terreno &terreno,
                                 float distancia, float velocidade,
                                 float entreEixos, float raio,
                                 float desvioLateral, float anguloGuinada) {
    if (!(entreEixos > 0 && entreEixos < nav.comprimento() && raio > 0) ||
        !std::isfinite(desvioLateral) || !std::isfinite(anguloGuinada))
        throw std::invalid_argument("Dimensões inválidas para a bicicleta");
    const float d = std::clamp(distancia, 0.f, nav.comprimento());
    const float metade = entreEixos/2.f;
    const float centro = std::clamp(d, metade, nav.comprimento()-metade);
    glm::vec3 rumoHorizontal = nav.posicao(centro+0.5f)-nav.posicao(centro-0.5f);
    rumoHorizontal.y = 0.f;
    const float comprimentoRumo = glm::length(rumoHorizontal);
    if (!std::isfinite(comprimentoRumo) || comprimentoRumo <= 1e-6f)
        throw std::runtime_error("Direção inválida no percurso");
    const glm::vec3 rumoRota = nav.posicao(centro+0.5f)-nav.posicao(centro-0.5f);
    const float c = std::cos(anguloGuinada), s = std::sin(anguloGuinada);
    const glm::vec3 direcaoRota(
        rumoRota.x*c + rumoRota.z*s, rumoRota.y,
        -rumoRota.x*s + rumoRota.z*c);
    const glm::vec2 lateralXZ(rumoHorizontal.z/comprimentoRumo,
                              -rumoHorizontal.x/comprimentoRumo);
    glm::vec3 meio = nav.posicao(centro) +
        glm::vec3(lateralXZ.x*desvioLateral, 0.f, lateralXZ.y*desvioLateral);
    meio.y = terreno.getHeight(meio.x, meio.z);
    glm::vec3 tras = meio - glm::normalize(direcaoRota)*metade;
    glm::vec3 frente = meio + glm::normalize(direcaoRota)*metade;
    tras.y = terreno.getHeight(tras.x, tras.z);
    frente.y = terreno.getHeight(frente.x, frente.z);
    const glm::vec3 vertical(0,1,0);
    const glm::vec3 origem = (tras+frente)*0.5f + vertical*0.003f;
    const glm::vec3 eixo = glm::normalize(frente-tras);
    const glm::vec3 lateral = glm::normalize(glm::cross(vertical,eixo));
    const glm::vec3 cima = glm::cross(eixo,lateral);

    // Usar uma secante mais longa para a câmara e para a inclinação nas curvas.
    const float janela = entreEixos*1.5f;
    glm::vec3 a = nav.posicao(centro)-nav.posicao(centro-janela);
    glm::vec3 b = nav.posicao(centro+janela)-nav.posicao(centro);
    a.y = b.y = 0;
    const float curva = std::atan2(glm::cross(a,b).y, glm::dot(a,b));
    const float guinadaCurva = std::clamp(curva*entreEixos/janela,-0.6f,0.6f);
    const float inclinacao = glm::smoothstep(0.f,12.f,std::abs(velocidade)) *
                             std::clamp(2.4f*curva,-0.5f,0.5f);
    const glm::vec3 normal = cima*std::cos(inclinacao)+lateral*std::sin(inclinacao);
    const glm::mat4 modelo(glm::vec4(glm::cross(normal,eixo),0),glm::vec4(normal,0),
                           glm::vec4(eixo,0),glm::vec4(origem,1));

    // Acompanhar o declive médio sem inclinar o horizonte com o ciclista.
    const glm::vec3 secante = nav.posicao(centro+janela)-nav.posicao(centro-janela);
    const glm::vec3 rumoCamera = glm::normalize(a+b);
    const float declive = secante.y/glm::length(a+b);
    const glm::vec3 alvo = origem + vertical*(1.28f*entreEixos);
    glm::vec3 olho = origem + entreEixos*(1.65f*vertical - 2.68f*(rumoCamera+declive*vertical));
    // Elevar a câmara se a encosta ocultar o ciclista.
    for (int i=1;i<=16;++i) {
        float t = i/16.f;
        glm::vec3 p = glm::mix(origem + vertical*(0.1f*entreEixos),olho,t);
        float falta = terreno.getHeight(p.x,p.z) + 0.1f*t*entreEixos - p.y;
        olho.y += std::max(0.f,falta)/t;
    }
    return {modelo,(centro-metade)/raio,guinadaCurva,{olho,alvo}};
}

float atualizarDirecaoRoda(float atual, bool esquerda, bool direita, double segundos) {
    constexpr float limite = 0.610865238f;
    constexpr double velocidade = 3.0;
    if (!std::isfinite(atual) || atual < -limite || atual > limite ||
        !std::isfinite(segundos) || segundos < 0.0)
        throw std::invalid_argument("Ângulo ou tempo de direção inválido");

    const float alvo = (int(esquerda) - int(direita)) * limite;
    const float passo = static_cast<float>(std::min(segundos * velocidade,
                                                     2.0 * limite));
    return atual + std::clamp(alvo - atual, -passo, passo);
}

float atualizarDesvioLateral(float atual, float velocidade, float direcaoRoda,
                            double segundos) {
    constexpr double limite = 0.7;
    constexpr double sensibilidade = 0.25;
    if (!std::isfinite(atual) || atual < -limite || atual > limite ||
        !std::isfinite(velocidade) || !std::isfinite(direcaoRoda) ||
        !std::isfinite(segundos) || segundos < 0.0)
        throw std::invalid_argument("Estado inválido para a direção da bicicleta");

    const double desvio = atual + velocidade * std::sin(direcaoRoda) *
                                      sensibilidade * segundos;
    return static_cast<float>(std::clamp(desvio, -limite, limite));
}

Vista vistaPiloto(const PoseBicicleta &bike, float escala, float velocidade, bool oscilacao) {
    float balanço = oscilacao ? .012f * glm::smoothstep(0.f,14.f,std::abs(velocidade))
                                   * std::sin(bike.rotacaoRodas/3.f) : 0.f;
    glm::vec3 olho = bike.modelo * glm::vec4(0, escala*(1.51f+balanço), -.105f*escala,1);
    glm::vec3 rumo = bike.modelo * glm::vec4(bike.direcao*.8f,-.33f,1,0);
    return {olho,olho+rumo};
}
