#pragma once
#include <GL/glew.h>
#include "ambiente/terreno/terreno.h"
#include "ambiente/skybox.h"

struct Malha {
    GLuint vao, vbo, ebo;
    GLsizei quantidade;
};

struct Cena {
    Malha solo, arvores, trilho;
    Skybox ceu;
    GLuint programa, programaTrilho, texturas[3];
    GLint matriz, matrizTrilho, plantas, olho;
};

struct Percurso;

Terreno prepararTerreno(const char *mapa);
Cena criarCena(const Terreno &terreno, const Percurso &percurso);
void desenharCena(const Cena &cena, int largura, int altura, glm::vec3 olho, glm::vec3 alvo);
void libertarCena(const Cena &cena);
