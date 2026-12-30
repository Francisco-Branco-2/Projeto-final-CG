#include "comum/inicializarGL.h"
#include "ambiente/cena.h"
#include <GLFW/glfw3.h>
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
        Cena cena = criarCena(terreno);
        glm::vec3 olho(0, 39, 106);

        while (!glfwWindowShouldClose(janela)) {
            glfwPollEvents();
            if (glfwGetKey(janela, GLFW_KEY_ESCAPE)) break;
            int largura, altura;
            glfwGetFramebufferSize(janela, &largura, &altura);
            if (largura == 0 || altura == 0) {
                glfwWaitEvents();
                continue;
            }
            desenharCena(cena, largura, altura, olho);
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
