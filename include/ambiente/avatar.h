#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

struct MaterialAvatar {
    GLsizei indices = 0;
    glm::vec3 cor{};
    GLuint textura = 0, normal = 0, orm = 0;
};

struct ModeloAvatar {
    GLuint vao = 0, uv = 0, ebo = 0, poses = 0;
    unsigned vertices = 0, fotogramas = 0;
    std::vector<MaterialAvatar> materiais;
};

struct Avatar {
    ModeloAvatar ciclista, bicicleta;
    GLuint programa = 0, profundidade = 0, sombra = 0;
    GLuint fbo = 0, mapaLuz = 0, mapaCena = 0;
    mutable int largura = 0, altura = 0;
};

Avatar criarAvatar();
// As fases são medidas em voltas completas. A matriz inclui a escala do conjunto.
void desenharAvatar(const Avatar &avatar, int largura, int altura,
                    glm::vec3 olho, glm::vec3 alvo, const glm::mat4 &modelo,
                    float voltaRodas, float voltaPedais, float direcaoRoda,
                    float sol, float fov=62.f, bool primeiraPessoa=false,
                    bool noite=false, glm::vec3 lanternaPosicao=glm::vec3(0),
                    glm::vec3 lanternaDirecao=glm::vec3(0,0,1),
                    bool lanternaLigada=true);
void libertarAvatar(const Avatar &avatar);
