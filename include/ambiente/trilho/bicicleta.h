#pragma once
#include "ambiente/trilho/navegacao.h"

// Origem local no ponto médio entre os contactos com o solo.
// Eixos locais X lateral, Y vertical e Z no sentido de marcha.
struct PoseBicicleta {
    glm::mat4 modelo;
    float rotacaoRodas;
    float direcao;
    Vista camara;
};

PoseBicicleta posicionarBicicleta(const Navegacao &nav, const Terreno &terreno,
                                 float distancia, float velocidade,
                                 float entreEixos, float raio,
                                 float desvioLateral = 0.f, float guinada = 0.f);

Vista vistaPiloto(const PoseBicicleta &bike, float escala, float velocidade, bool oscilacao);
float atualizarDirecaoRoda(float atual, bool esquerda, bool direita, double segundos);
float atualizarDesvioLateral(float atual, float velocidade, float direcaoRoda,
                            double segundos);
