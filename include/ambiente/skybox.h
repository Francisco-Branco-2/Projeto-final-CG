#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>

struct Skybox {
    GLuint programa, vao, textura;
    GLint inversa, noite;
};

Skybox criarSkybox(GLuint programa);
void desenharCeu(const Skybox &ceu, const glm::mat4 &projecao, const glm::mat4 &vista,
                 bool noite=false);
void libertarSkybox(const Skybox &ceu);
