#pragma once
#include <GL/glew.h>
#include "ambiente/terreno/terreno.h"
#include "ambiente/skybox.h"

struct Malha {
    GLuint vao, vbo, ebo;
    GLsizei quantidade;
};

struct Cena {
    Malha solo, arvores;
    Skybox ceu;
    GLuint programa, texturas[3];
    GLint matriz, plantas, olho;
};

Terreno prepararTerreno(const char *mapa);
Cena criarCena(const Terreno &terreno);
void desenharCena(const Cena &cena, int largura, int altura, glm::vec3 olho);
void libertarCena(const Cena &cena);
