#include "ambiente/skybox.h"
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

static GLuint criarCeu() {
    GLuint textura;
    glGenTextures(1, &textura);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textura);
    const int lado = 128;
    unsigned char pixels[lado * lado * 3];
    for (int face = 0; face < 6; face++) {
        for (int y = 0; y < lado; y++) {
            for (int x = 0; x < lado; x++) {
                float u = 2.f * x / (lado - 1) - 1.f;
                float v = 2.f * y / (lado - 1) - 1.f;
                // Direções das faces +X, -X, +Y, -Y, +Z e -Z.
                glm::vec3 faces[] = {{1,-v,-u},{-1,-v,u},{u,1,v},
                                     {u,-1,-v},{u,-v,1},{-u,-v,-1}};
                glm::vec3 d = glm::normalize(faces[face]);
                glm::vec3 cor = glm::mix(glm::vec3(0.86f), glm::vec3(0.73f,0.78f,0.84f),
                                         glm::max(0.f,d.y));
                for (int i = 0; i < 3; i++)
                    pixels[(y*lado+x)*3+i] = static_cast<unsigned char>(255*cor[i]);
            }
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB8,
                     lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return textura;
}

Skybox criarSkybox(GLuint programa) {
    Skybox ceu;
    ceu.programa = programa;
    glGenVertexArrays(1, &ceu.vao);
    glActiveTexture(GL_TEXTURE3);
    ceu.textura = criarCeu();
    glUseProgram(programa);
    glUniform1i(glGetUniformLocation(programa, "ceu"), 3);
    ceu.inversa = glGetUniformLocation(programa, "inversa");
    ceu.noite = glGetUniformLocation(programa, "noite");
    return ceu;
}

// O céu é o último desenho da cena e fica no plano mais distante.
void desenharCeu(const Skybox &ceu, const glm::mat4 &projecao, const glm::mat4 &vista,
                 bool noite) {
    glUseProgram(ceu.programa);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, ceu.textura);
    // Usar apenas a rotação da câmara para manter o céu centrado.
    glm::mat4 inversa = glm::inverse(projecao * glm::mat4(glm::mat3(vista)));
    glUniformMatrix4fv(ceu.inversa, 1, GL_FALSE, glm::value_ptr(inversa));
    glUniform1f(ceu.noite, noite ? 1.f : 0.f);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glBindVertexArray(ceu.vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glActiveTexture(GL_TEXTURE0);
}

void libertarSkybox(const Skybox &ceu) {
    glDeleteTextures(1, &ceu.textura);
    glDeleteVertexArrays(1, &ceu.vao);
    glDeleteProgram(ceu.programa);
}
