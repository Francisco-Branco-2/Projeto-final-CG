#include "ambiente/estruturas.h"
#include "ambiente/cena.h"
#include "ambiente/compute.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/texturas.h"
#include "ambiente/vegetacao.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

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

template <class Geometria>
Malha carregar(const Geometria &t) {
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

// A faixa e o solo partilham a normal e a sombra do relevo. Interpolar
// evita mudanças bruscas de iluminação na passagem entre células.
Malha carregarTrilho(const Terreno &t, const Percurso &percurso) {
    auto trilho = criarMalhaPercurso(t, percurso, 2.25f);
    for (Vertice &v : trilho.vertices) {
        glm::vec3 local = (v.posicao - t.vertices.front().posicao) / t.passo;
        float x = glm::clamp(local.x, 0.f, float(t.largura - 1));
        float z = glm::clamp(local.z, 0.f, float(t.fundo - 1));
        int i = std::min(int(x), t.largura - 2);
        int j = std::min(int(z), t.fundo - 2);
        int a = j * t.largura + i, b = a + t.largura;
        // A mesma diagonal que Terreno::getHeight, com pesos baricêntricos.
        float u = x-i, w = z-j;
        const Vertice &esquerda = t.vertices[b];
        const Vertice &direita = t.vertices[a+1];
        const Vertice &canto = t.vertices[u+w <= 1.f ? a : b+1];
        if (u+w > 1.f) {
            float anterior = u;
            u = 1.f-w;
            w = 1.f-anterior;
        }
        // Só normalizar no fragment shader, tal como na superfície original.
        v.normal = (1-u-w)*canto.normal + u*direita.normal + w*esquerda.normal;
        v.sol = (1-u-w)*canto.sol + u*direita.sol + w*esquerda.sol;
    }
    return carregar(trilho);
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
    if (!GLEW_VERSION_4_3) return criarTerreno(mapa,true,true);
    Terreno terreno = criarTerreno(mapa,false,true);
    GLuint calculo = ligar({shader(GL_COMPUTE_SHADER, "shaders/terreno/terreno.comp")});
    calcularNormaisGPU(terreno, calculo);
    glDeleteProgram(calculo);
    return terreno;
}

Cena criarCena(const Terreno &terreno, const Percurso &percurso) {
    Cena cena;
    cena.programa = ligar({shader(GL_VERTEX_SHADER,"shaders/terreno/terreno.vert"),
                              shader(GL_FRAGMENT_SHADER,"shaders/terreno/terreno.frag")});
    GLuint ceu = ligar({shader(GL_VERTEX_SHADER,"shaders/skybox/skybox.vert"),
                        shader(GL_FRAGMENT_SHADER,"shaders/skybox/skybox.frag")});
    cena.ceu = criarSkybox(ceu);
    cena.solo = carregar(terreno);
    Vegetacao vegetacao = criarVegetacao(terreno, percurso);
    cena.arvores = carregar(vegetacao.malha);
    cena.obstaculos = std::move(vegetacao.obstaculos);
    cena.trilho = carregarTrilho(terreno, percurso);
    glUseProgram(cena.programa);
    const auto &p = percurso.amostras;
    Referencial partida(p.front(),p[1]-p.front());
    Referencial meta(p.back(),p.back()-p[p.size()-2]);
    Terreno estruturas;
    criarPartida(estruturas,terreno,partida);
    criarTenda(estruturas,terreno,meta);
    cena.estruturas = carregar(estruturas);
    auto configurar = [&](const char *nome, const Referencial &r) {
        glUniform4f(glGetUniformLocation(cena.programa,nome),
                    r.centro.x,r.centro.z,r.frente.x,r.frente.z);
    };
    configurar("partida",partida);
    configurar("meta",meta);
    auto obstaculo = [&](glm::vec3 centro, float raio) {
        cena.obstaculos.push_back({{centro.x,centro.z},raio});
    };
    for (float x : {-1.15f,1.15f})
        for (int i=-5;i<=5;i++)
            obstaculo(partida.ponto(x,0,i*.27f),.16f);
    for (int i=0;i<6;i++) {
        float a = glm::radians(60.f*i);
        obstaculo(meta.ponto(3.6f*std::cos(a),0,3.6f*std::sin(a)),.22f);
    }
    const char *nomes[] = {"relva", "terra", "rocha"};
    for (int i = 0; i < 3; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        cena.texturas[i] = criarTexturaSolo(i);
        glUniform1i(glGetUniformLocation(cena.programa, nomes[i]), i);
    }
    // A distribuição dos materiais adapta-se ao recorte selecionado.
    auto extremos = std::minmax_element(terreno.vertices.begin(), terreno.vertices.end(),
        [](const Vertice &a, const Vertice &b) { return a.posicao.y < b.posicao.y; });
    glUniform2f(glGetUniformLocation(cena.programa, "altitudes"),
                extremos.first->posicao.y, extremos.second->posicao.y);
    const auto &origem = terreno.vertices.front().posicao;
    glUniform2f(glGetUniformLocation(cena.programa, "origem"), origem.x, origem.z);
    cena.matriz = glGetUniformLocation(cena.programa, "MVP");
    cena.tipo = glGetUniformLocation(cena.programa, "tipo");
    cena.olho = glGetUniformLocation(cena.programa, "olho");
    glEnable(GL_DEPTH_TEST);
    return cena;
}

void desenharCena(const Cena &cena, int largura, int altura, glm::vec3 olho,
                  glm::vec3 alvo, float fov, bool noite,
                  glm::vec3 lanternaPosicao, glm::vec3 lanternaDirecao,
                  bool lanternaLigada) {
    glViewport(0, 0, largura, altura);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(cena.programa);

    // Os vértices já estão no espaço do mundo, por isso M é a identidade.
    glm::mat4 V = glm::lookAt(olho, alvo, glm::vec3(0,1,0));
    glm::mat4 P = glm::perspective(glm::radians(fov), float(largura)/altura, 0.1f, 500.f);
    glm::mat4 MVP = P * V;
    glUniformMatrix4fv(cena.matriz, 1, GL_FALSE, glm::value_ptr(MVP));
    glUniform3fv(cena.olho, 1, glm::value_ptr(olho));
    glUniform1f(glGetUniformLocation(cena.programa, "noite"), noite ? 1.f : 0.f);
    glUniform3fv(glGetUniformLocation(cena.programa, "lanternaPosicao"),
                 1, glm::value_ptr(lanternaPosicao));
    glUniform3fv(glGetUniformLocation(cena.programa, "lanternaDirecao"),
                 1, glm::value_ptr(lanternaDirecao));
    glUniform1f(glGetUniformLocation(cena.programa, "lanternaLigada"),
                noite && lanternaLigada ? 1.f : 0.f);

    enum { SOLO = 0, VEGETACAO = 1, TRILHO = 2, ESTRUTURAS = 3 };
    glUniform1i(cena.tipo, SOLO);
    desenhar(cena.solo);
    glUniform1i(cena.tipo, VEGETACAO);
    desenhar(cena.arvores);
    glUniform1i(cena.tipo, TRILHO);
    // À distância, a faixa e o solo podem ter a mesma profundidade quantizada.
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(0.f, -2.f);
    desenhar(cena.trilho);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glUniform1i(cena.tipo, ESTRUTURAS);
    desenhar(cena.estruturas);
    desenharCeu(cena.ceu, P, V, noite);
}

void libertarCena(const Cena &cena) {
    glUseProgram(0);
    libertar(cena.solo);
    libertar(cena.arvores);
    libertar(cena.trilho);
    libertar(cena.estruturas);
    glDeleteTextures(3, cena.texturas);
    glDeleteProgram(cena.programa);
    libertarSkybox(cena.ceu);
}
