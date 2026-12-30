#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>

struct Skybox {
    GLuint programa, vao, textura;
    GLint inversa;
};

Skybox criarSkybox(GLuint programa);
void desenharCeu(const Skybox &ceu, const glm::mat4 &projecao, const glm::mat4 &vista);
void libertarSkybox(const Skybox &ceu);
