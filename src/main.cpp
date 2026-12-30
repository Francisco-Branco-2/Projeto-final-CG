#include "comum/inicializarGL.h"
#include "ambiente/cena.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/trilho/spline.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

GLFWwindow *criarJanela() {
    if (!glfwInit()) throw std::runtime_error("GLFW indisponível");
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    // Tentar OpenGL 4.3 para o compute shader e aceitar 3.3 como alternativa.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    GLFWwindow *janela = glfwCreateWindow(1280, 720, "Bike Trail - Ambiente", nullptr, nullptr);
    if (!janela) {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        janela = glfwCreateWindow(1280, 720, "Bike Trail - Ambiente", nullptr, nullptr);
    }
    if (!janela) throw std::runtime_error("Erro ao criar janela");
    glfwMakeContextCurrent(janela);
    glfwSwapInterval(1);
    inicializarGL();
    return janela;
}

int main() {
    try {
        GLFWwindow *janela = criarJanela();
        Terreno terreno = prepararTerreno("build/serra.pgm");
        Percurso percurso = criarPercurso(terreno);
        Spline spline(percurso.pontosControlo);
        Cena cena = criarCena(terreno, percurso);
        float progresso = 0.f;
        double instanteAnterior = glfwGetTime();
        const float velocidade = 0.08f;

        while (!glfwWindowShouldClose(janela)) {
            glfwPollEvents();
            if (glfwGetKey(janela, GLFW_KEY_ESCAPE)) break;
            const double instanteAtual = glfwGetTime();
            const float delta = std::min(
                static_cast<float>(instanteAtual - instanteAnterior), 0.1f);
            instanteAnterior = instanteAtual;

            const int avancar =
                glfwGetKey(janela, GLFW_KEY_W) || glfwGetKey(janela, GLFW_KEY_UP);
            const int recuar =
                glfwGetKey(janela, GLFW_KEY_S) || glfwGetKey(janela, GLFW_KEY_DOWN);
            progresso = std::clamp(
                progresso + (avancar - recuar) * velocidade * delta, 0.f, 1.f);

            int largura, altura;
            glfwGetFramebufferSize(janela, &largura, &altura);
            if (largura == 0 || altura == 0) {
                glfwWaitEvents();
                continue;
            }

            const glm::vec2 posicao = spline.posicao(progresso);
            const glm::vec2 tangente = spline.tangente(progresso);
            const float comprimento = glm::length(tangente);
            if (!std::isfinite(comprimento) || comprimento <= 1e-6f)
                throw std::runtime_error("Tangente inválida no percurso");
            const glm::vec2 direcao = tangente / comprimento;
            const glm::vec2 posicaoAlvo = posicao + 8.f * direcao;
            const glm::vec3 olho(
                posicao.x, terreno.getHeight(posicao.x, posicao.y) + 1.8f, posicao.y);
            const glm::vec3 alvo(
                posicaoAlvo.x, terreno.getHeight(posicaoAlvo.x, posicaoAlvo.y) + 1.4f,
                posicaoAlvo.y);
            desenharCena(cena, largura, altura, olho, alvo);
            glfwSwapBuffers(janela);
        }
        libertarCena(cena);
        glfwDestroyWindow(janela);
    } catch (const std::exception &erro) {
        std::cerr << erro.what() << '\n';
        glfwTerminate();
        return 1;
    }
    glfwTerminate();
    return 0;
}
