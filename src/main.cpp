#include "comum/inicializarGL.h"
#include "ambiente/cena.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/trilho/navegacao.h"
#include "ambiente/trilho/movimento.h"
#include "ambiente/trilho/bicicleta.h"
#include "ambiente/avatar.h"
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>

struct Controlos {
    Movimento movimento;
    bool oscilacao = true;
    bool seguir = false;
    bool mapaAereo = false;
};

void tecla(GLFWwindow *janela, int codigo, int, int acao, int) {
    if (acao != GLFW_PRESS) return;
    auto &c = *static_cast<Controlos *>(glfwGetWindowUserPointer(janela));
    switch (codigo) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(janela, GLFW_TRUE); break;
        case GLFW_KEY_SPACE: c.movimento.alternarPausa(); break;
        case GLFW_KEY_R: c.movimento.reiniciar(); break;
        case GLFW_KEY_M: c.mapaAereo = !c.mapaAereo; break;
        case GLFW_KEY_C: c.mapaAereo = false; c.seguir = !c.seguir; break;
        case GLFW_KEY_B: c.oscilacao = !c.oscilacao; break;
        default: return;
    }
    glfwSetWindowTitle(janela, c.movimento.pausado() ? "Bike Trail - Pausa" : "Bike Trail");
}

GLFWwindow *criarJanela() {
    if (!glfwInit()) throw std::runtime_error("GLFW indisponível. Executa a simulação numa sessão gráfica com OpenGL 3.3 ou superior.");
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    // Tentar OpenGL 4.3 para o compute shader e aceitar 3.3 como alternativa.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    GLFWwindow *janela = glfwCreateWindow(1280, 720, "Bike Trail", nullptr, nullptr);
    if (!janela) {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        janela = glfwCreateWindow(1280, 720, "Bike Trail", nullptr, nullptr);
    }
    if (!janela) throw std::runtime_error("Erro ao criar janela");
    glfwMakeContextCurrent(janela);
    glfwSwapInterval(1);
    inicializarGL();
    return janela;
}

int main(int argc, char **argv) {
    try {
        GLFWwindow *janela = criarJanela();
        const char *mapa = argc > 1 ? argv[1] : "assets/heightmaps/torre.pgm";
        std::cout << "Mapa selecionado: " << mapa << std::endl;
        Terreno terreno = prepararTerreno(mapa);
        Percurso percurso = criarPercurso(terreno);
        Navegacao navegacao(terreno, percurso);
        Controlos controlos{Movimento(navegacao.comprimento())};
        glfwSetWindowUserPointer(janela, &controlos);
        glfwSetKeyCallback(janela, tecla);
        Cena cena = criarCena(terreno, percurso);
        Avatar avatar = criarAvatar();
        std::cout << "W/↑ e S/↓: acelerar ou travar. Prima de novo após parar para inverter.\n"
                     "Espaço: pausa | R: reiniciar | B: oscilação da câmara | C: mudar vista | M: vista aérea | Esc: sair\n";
        double anterior = glfwGetTime();
        while (!glfwWindowShouldClose(janela)) {
            glfwPollEvents();
            int largura, altura;
            glfwGetFramebufferSize(janela, &largura, &altura);
            if (largura == 0 || altura == 0) {
                glfwWaitEvents();
                anterior = glfwGetTime();
                continue;
            }

            const double agora = glfwGetTime();
            const double delta = std::min(agora - anterior, 0.25);
            anterior = agora;
            Movimento &movimento = controlos.movimento;
            movimento.atualizar(delta,
                glfwGetKey(janela, GLFW_KEY_W) || glfwGetKey(janela, GLFW_KEY_UP),
                glfwGetKey(janela, GLFW_KEY_S) || glfwGetKey(janela, GLFW_KEY_DOWN));
            // Escala visual relativa à largura do trilho. A bicicleta mede
            // 1,225 m entre eixos e tem pneus de raio 0,3688 m.
            constexpr float escala = 0.5f;
            auto bike = posicionarBicicleta(navegacao, terreno, movimento.distancia(),
                                            movimento.velocidade(), 1.225f*escala, 0.3688f*escala);
            const Vista vista = controlos.mapaAereo ? Vista{{0,174,64},{0,30,14}}
                : controlos.seguir ? bike.camara
                : vistaPiloto(bike, escala, movimento.velocidade(), controlos.oscilacao);
            desenharCena(cena, largura, altura, vista.olho, vista.alvo);
             {
                const glm::vec3 local = (glm::vec3(bike.modelo[3])-terreno.vertices.front().posicao)/terreno.passo;
                int x = std::clamp(int(local.x+0.5f),0,terreno.largura-1);
                int z = std::clamp(int(local.z+0.5f),0,terreno.fundo-1);
                float sol = terreno.vertices[z*terreno.largura+x].sol;
                float voltas = bike.rotacaoRodas / glm::two_pi<float>();
                desenharAvatar(avatar, largura, altura, vista.olho, vista.alvo,
                               glm::scale(bike.modelo,glm::vec3(escala)),voltas,voltas/3.f,sol,!controlos.seguir && !controlos.mapaAereo);
            }
            glfwSwapBuffers(janela);
        }
        libertarAvatar(avatar);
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
