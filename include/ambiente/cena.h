#pragma once
#include <GL/glew.h>
#include "ambiente/trilho/colisao.h"
#include "ambiente/terreno/terreno.h"
#include "ambiente/skybox.h"

struct Malha {
    GLuint vao, vbo, ebo;
    GLsizei quantidade;
};

struct Cena {
    Malha solo, arvores, trilho, estruturas;
    std::vector<ObstaculoCircular> obstaculos;
    Skybox ceu;
    GLuint programa, texturas[3];
    GLint matriz, tipo, olho;
};

struct Percurso;

Terreno prepararTerreno(const char *mapa);
Cena criarCena(const Terreno &terreno, const Percurso &percurso);
void desenharCena(const Cena &cena, int largura, int altura, glm::vec3 olho,
                  glm::vec3 alvo, float fov, bool noite);
void libertarCena(const Cena &cena);
