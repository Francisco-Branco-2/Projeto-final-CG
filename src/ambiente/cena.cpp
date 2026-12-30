#include "ambiente/cena.h"
#include "ambiente/compute.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/texturas.h"
#include "ambiente/vegetacao.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
GLuint shader(GLenum tipo, const char *nome) {
    std::ifstream ficheiro(nome);
    if (!ficheiro) throw std::runtime_error(std::string("Não foi possível abrir ") + nome);
    std::stringstream texto;
    texto << ficheiro.rdbuf();
    std::string codigo = texto.str();
    const char *fonte = codigo.c_str();
    GLuint id = glCreateShader(tipo);
    glShaderSource(id, 1, &fonte, nullptr);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char erro[1024];
        glGetShaderInfoLog(id, sizeof erro, nullptr, erro);
        throw std::runtime_error(std::string(nome) + erro);
    }
    return id;
}


GLuint ligar(std::initializer_list<GLuint> shaders) {
    GLuint programa = glCreateProgram();
    for (GLuint id : shaders) {
        glAttachShader(programa,id);
        glDeleteShader(id);
    }
    glLinkProgram(programa);
    GLint ok;
    glGetProgramiv(programa, GL_LINK_STATUS, &ok);
    if (!ok) {
        char erro[2048];
        glGetProgramInfoLog(programa,sizeof erro,nullptr,erro);
        throw std::runtime_error(erro);
    }
    return programa;
}

Malha carregar(const Terreno &t) {
    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, t.vertices.size()*sizeof(Vertice), t.vertices.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, t.indices.size()*sizeof(unsigned), t.indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), (void*)offsetof(Vertice, normal));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertice), (void*)offsetof(Vertice, uv));
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertice), (void*)offsetof(Vertice, sol));
    for (int i = 0; i < 4; i++) glEnableVertexAttribArray(i);


    return {vao,vbo,ebo,GLsizei(t.indices.size())};
}

Malha carregar(const MalhaPercurso &m) {
    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, m.vertices.size()*sizeof(Vertice), m.vertices.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.indices.size()*sizeof(unsigned), m.indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), nullptr);
    glEnableVertexAttribArray(0);
    return {vao,vbo,ebo,GLsizei(m.indices.size())};
}

void desenhar(const Malha &m) {
    glBindVertexArray(m.vao);
    glDrawElements(GL_TRIANGLES,m.quantidade,GL_UNSIGNED_INT,nullptr);
}

void libertar(const Malha &m) {
    glDeleteBuffers(1,&m.vbo);
    glDeleteBuffers(1,&m.ebo);
    glDeleteVertexArrays(1,&m.vao);
}

}

Terreno prepararTerreno(const char *mapa) {
    // O OpenGL 3.3 usa as normais calculadas no CPU.
    if (!GLEW_VERSION_4_3) return criarTerreno(mapa);
    Terreno terreno = criarTerreno(mapa, false);
    GLuint calculo = ligar({shader(GL_COMPUTE_SHADER, "shaders/terreno/terreno.comp")});
    calcularNormaisGPU(terreno, calculo);
    glDeleteProgram(calculo);
    return terreno;
}

Cena criarCena(const Terreno &terreno, const Percurso &percurso) {
    Cena cena;
    cena.programa = ligar({shader(GL_VERTEX_SHADER,"shaders/terreno/terreno.vert"),
                              shader(GL_FRAGMENT_SHADER,"shaders/terreno/terreno.frag")});
    cena.programaTrilho = ligar({shader(GL_VERTEX_SHADER,"shaders/trilho/trilho.vert"),
                                 shader(GL_FRAGMENT_SHADER,"shaders/trilho/trilho.frag")});
    GLuint ceu = ligar({shader(GL_VERTEX_SHADER,"shaders/skybox/skybox.vert"),
                        shader(GL_FRAGMENT_SHADER,"shaders/skybox/skybox.frag")});
    cena.ceu = criarSkybox(ceu);
    cena.solo = carregar(terreno);
    cena.arvores = carregar(criarVegetacao(terreno));
    cena.trilho = carregar(criarMalhaPercurso(terreno, percurso));
    glUseProgram(cena.programa);
    const char *nomes[] = {"relva", "terra", "rocha"};
    for (int i = 0; i < 3; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        cena.texturas[i] = criarTexturaSolo(i);
        glUniform1i(glGetUniformLocation(cena.programa, nomes[i]), i);
    }
    cena.matriz = glGetUniformLocation(cena.programa, "MVP");
    cena.matrizTrilho = glGetUniformLocation(cena.programaTrilho, "MVP");
    cena.plantas = glGetUniformLocation(cena.programa, "vegetacao");
    cena.olho = glGetUniformLocation(cena.programa, "olho");
    glEnable(GL_DEPTH_TEST);
    return cena;
}

void desenharCena(const Cena &cena, int largura, int altura, glm::vec3 olho, glm::vec3 alvo) {
    glViewport(0, 0, largura, altura);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(cena.programa);

    // Os vértices já estão no espaço do mundo, por isso M é a identidade.
    glm::mat4 V = glm::lookAt(olho, alvo, glm::vec3(0,1,0));
    glm::mat4 P = glm::perspective(glm::radians(30.f), float(largura)/altura, 0.5f, 500.f);
    glm::mat4 MVP = P * V;
    glUniformMatrix4fv(cena.matriz, 1, GL_FALSE, glm::value_ptr(MVP));
    glUniform3fv(cena.olho, 1, glm::value_ptr(olho));

    glUniform1i(cena.plantas, 0);
    desenhar(cena.solo);
    glUniform1i(cena.plantas, 1);
    desenhar(cena.arvores);
    glUseProgram(cena.programaTrilho);
    glUniformMatrix4fv(cena.matrizTrilho, 1, GL_FALSE, glm::value_ptr(MVP));
    desenhar(cena.trilho);
    desenharCeu(cena.ceu, P, V);
}

void libertarCena(const Cena &cena) {
    glUseProgram(0);
    libertar(cena.solo);
    libertar(cena.arvores);
    libertar(cena.trilho);
    glDeleteTextures(3, cena.texturas);
    glDeleteProgram(cena.programa);
    glDeleteProgram(cena.programaTrilho);
    libertarSkybox(cena.ceu);
}
