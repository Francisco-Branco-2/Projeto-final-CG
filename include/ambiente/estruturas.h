#pragma once
#include "ambiente/terreno/terreno.h"

// Eixos horizontais locais alinhados com o sentido de passagem.
struct Referencial {
    glm::vec3 centro, lateral, frente;

    Referencial(glm::vec3 origem, glm::vec3 sentido) : centro(origem) {
        frente = glm::normalize(glm::vec3(sentido.x,0,sentido.z));
        lateral = glm::vec3(frente.z,0,-frente.x);
    }

    glm::vec3 ponto(float x, float y, float z) const {
        return centro + lateral*x + glm::vec3(0,y,0) + frente*z;
    }
};

// uv.x seleciona o acabamento e uv.y modula a cor.
void criarPartida(Terreno &malha, const Terreno &solo, const Referencial &r);
void criarTenda(Terreno &malha, const Terreno &solo, const Referencial &r);
