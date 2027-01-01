#include "comum/inicializarGL.h"
#include "ambiente/cena.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/trilho/navegacao.h"
#include "ambiente/trilho/movimento.h"
#include "ambiente/trilho/corrida.h"
#include "ambiente/trilho/bicicleta.h"
#include "ambiente/trilho/colisao.h"
#include "ambiente/avatar.h"
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

struct Controlos {
    Movimento movimento;
    Corrida corrida;
    float fasePedais = 0.f;
    float direcaoRoda = 0.f;
    float desvioLateral = 0.f;
    float guinada = 0.f;
    bool oscilacao = true;
    bool seguir = false;
    bool mapaAereo = false;
    bool noite = false;
    bool lanternaLigada = true;
    bool colisaoAnterior = false;
    bool chegadaAvisada = false;
};

void tecla(GLFWwindow *janela, int codigo, int, int acao, int) {
    if (acao != GLFW_PRESS) return;
    auto &c = *static_cast<Controlos *>(glfwGetWindowUserPointer(janela));
    switch (codigo) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(janela, GLFW_TRUE); break;
        case GLFW_KEY_SPACE: c.movimento.alternarPausa(); break;
        case GLFW_KEY_R:
            c.movimento.reiniciar();
            c.corrida.reiniciar();
            c.fasePedais = 0.f;
            c.direcaoRoda = 0.f;
            c.desvioLateral = 0.f;
            c.guinada = 0.f;
            c.colisaoAnterior = false;
            c.chegadaAvisada = false;
            break;
        case GLFW_KEY_M: c.mapaAereo = !c.mapaAereo; break;
        case GLFW_KEY_C: c.mapaAereo = false; c.seguir = !c.seguir; break;
        case GLFW_KEY_B: c.oscilacao = !c.oscilacao; break;
        case GLFW_KEY_N: c.noite = !c.noite; break;
        case GLFW_KEY_L: c.lanternaLigada = !c.lanternaLigada; break;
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
        Controlos controlos{Movimento(navegacao.comprimento()),
                            Corrida(navegacao.comprimento())};
        glfwSetWindowUserPointer(janela, &controlos);
        glfwSetKeyCallback(janela, tecla);
        Cena cena = criarCena(terreno, percurso);
        Avatar avatar = criarAvatar();
        std::cout << "W/↑ e S/↓: acelerar ou travar. Prima de novo após parar para inverter.\n"
                     "A/← e D/→: virar a roda dianteira e curvar enquanto avança.\n"
                     "Ao colidir com um obstáculo, a bicicleta pára; desvia ou recua para continuar.\n"
                     "Espaço: pausa | R: reiniciar | B: oscilação da câmara | C: mudar vista | M: vista aérea | N: modo noturno | L: lanterna | Esc: sair\n";
        constexpr float escala = 0.5f;
        constexpr float entreEixos = 1.225f * escala;
        constexpr float raioRoda = 0.3688f * escala;
        constexpr float raioBicicleta = 0.4f;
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
            const double distanciaAnterior = movimento.distancia();
            const float desvioAnterior = controlos.desvioLateral;
            const PoseBicicleta bikeAnterior = posicionarBicicleta(
                navegacao, terreno, static_cast<float>(distanciaAnterior),
                movimento.velocidade(), entreEixos, raioRoda,
                desvioAnterior, controlos.guinada);
            const bool avancar =
                glfwGetKey(janela, GLFW_KEY_W) || glfwGetKey(janela, GLFW_KEY_UP);
            const bool recuar =
                glfwGetKey(janela, GLFW_KEY_S) || glfwGetKey(janela, GLFW_KEY_DOWN);
            movimento.atualizar(delta, avancar, recuar);
            controlos.corrida.atualizar(
                movimento.pausado() ? 0.0 : delta,
                movimento.distancia(), avancar);
            if (controlos.corrida.finalizada() && !controlos.chegadaAvisada) {
                std::ostringstream tempo;
                tempo << std::fixed << std::setprecision(2) << controlos.corrida.tempo();
                std::cout << "Chegada! Tempo: " << tempo.str() << " s\n";
                controlos.chegadaAvisada = true;
                movimento.pararPorColisao(movimento.distancia());
            }
            const bool esquerda =
                glfwGetKey(janela, GLFW_KEY_A) || glfwGetKey(janela, GLFW_KEY_LEFT);
            const bool direita =
                glfwGetKey(janela, GLFW_KEY_D) || glfwGetKey(janela, GLFW_KEY_RIGHT);
            controlos.direcaoRoda = atualizarDirecaoRoda(
                controlos.direcaoRoda, esquerda, direita, delta);
            if (!movimento.pausado()) {
                controlos.desvioLateral = atualizarDesvioLateral(
                    controlos.desvioLateral, static_cast<float>(movimento.velocidade()),
                    controlos.direcaoRoda, delta);
                controlos.guinada = std::abs(movimento.velocidade()) > 0.01
                    ? 0.5f * controlos.direcaoRoda : 0.f;
            }
            // Escala visual relativa à largura do trilho. A bicicleta mede
            // 1,225 m entre eixos e tem pneus de raio 0,3688 m.
            PoseBicicleta bike = posicionarBicicleta(
                navegacao, terreno, static_cast<float>(movimento.distancia()),
                movimento.velocidade(), entreEixos, raioRoda,
                controlos.desvioLateral, controlos.guinada);
            const glm::vec3 inicioColisao = glm::vec3(bikeAnterior.modelo[3]);
            const glm::vec3 fimColisao = glm::vec3(bike.modelo[3]);
            if (colidiuComObstaculos({inicioColisao.x, inicioColisao.z},
                                     {fimColisao.x, fimColisao.z},
                                     raioBicicleta, cena.obstaculos)) {
                if (!controlos.colisaoAnterior)
                    std::cout << "Colisão com um obstáculo. Recua para continuar.\n";
                controlos.colisaoAnterior = true;
                movimento.pararPorColisao(distanciaAnterior);
                controlos.desvioLateral = desvioAnterior;
                controlos.guinada = 0.f;
                bike = posicionarBicicleta(
                    navegacao, terreno, static_cast<float>(distanciaAnterior),
                    0.f, entreEixos, raioRoda, desvioAnterior, 0.f);
            } else controlos.colisaoAnterior = false;
            if (avancar && !recuar && !movimento.pausado() && movimento.velocidade() > 0.0) {
                constexpr float voltasPedaisPorSegundo = 1.f;
                controlos.fasePedais += static_cast<float>(delta) * voltasPedaisPorSegundo;
                if (controlos.fasePedais >= 1.f) controlos.fasePedais -= 1.f;
            }
            const Vista vista = controlos.mapaAereo ? Vista{{0,174,64},{0,30,14}}
                : controlos.seguir ? bike.camara
                : vistaPiloto(bike, escala, movimento.velocidade(), controlos.oscilacao);
            const float fov = controlos.seguir
                ? std::clamp(62.f + 8.f * glm::smoothstep(0.f,6.5f,
                    static_cast<float>(std::abs(movimento.velocidade()))),
                    62.f,70.f)
                : 62.f;
            const glm::vec3 lanternaPosicao =
                bike.modelo * glm::vec4(0, escala*1.51f, -0.105f*escala, 1);
            const glm::vec3 lanternaDirecao =
                glm::normalize(bike.modelo * glm::vec4(0, 0, 1, 0));
            if (!movimento.pausado() && !controlos.corrida.finalizada()) {
                const double kmh = Corrida::velocidadeKmH(movimento.velocidade());
                std::ostringstream titulo;
                titulo << "Bike Trail - " << std::fixed << std::setprecision(1)
                       << kmh << " km/h";
                if (controlos.corrida.iniciada())
                    titulo << " - " << std::setprecision(1)
                           << controlos.corrida.tempo() << " s";
                if (controlos.noite)
                    titulo << " - Lanterna "
                           << (controlos.lanternaLigada ? "ligada" : "desligada");
                glfwSetWindowTitle(janela, titulo.str().c_str());
            }
            desenharCena(cena, largura, altura, vista.olho, vista.alvo,
                         fov, controlos.noite,
                         lanternaPosicao, lanternaDirecao,
                         controlos.lanternaLigada);
             {
                const glm::vec3 local = (glm::vec3(bike.modelo[3])-terreno.vertices.front().posicao)/terreno.passo;
                int x = std::clamp(int(local.x+0.5f),0,terreno.largura-1);
                int z = std::clamp(int(local.z+0.5f),0,terreno.fundo-1);
                float sol = terreno.vertices[z*terreno.largura+x].sol;
                if (controlos.noite) sol *= 0.28f;
                float voltas = bike.rotacaoRodas / glm::two_pi<float>();
                desenharAvatar(avatar, largura, altura, vista.olho, vista.alvo,
                               glm::scale(bike.modelo,glm::vec3(escala)),voltas,
                               controlos.fasePedais,controlos.direcaoRoda,sol,
                               fov,
                               !controlos.seguir && !controlos.mapaAereo,
                               controlos.noite,
                               lanternaPosicao, lanternaDirecao,
                               controlos.lanternaLigada);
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
