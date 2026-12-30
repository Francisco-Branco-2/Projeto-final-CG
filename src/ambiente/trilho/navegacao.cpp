#include "ambiente/trilho/navegacao.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
// A grelha do terreno tem arestas em X, Z e na diagonal X+Z constante.
// Separar nestas fronteiras torna cada troço retilíneo também em altitude.
void cortes(float a, float b, std::vector<float> &parametros) {
    for (float k = std::floor(std::min(a,b)) + 1.f; k < std::max(a,b); ++k)
        parametros.push_back((k-a)/(b-a));
}
}

Navegacao::Navegacao(const Terreno &terreno, const Percurso &percurso) {
    if (percurso.amostras.size() < 2 || terreno.vertices.empty() || !(terreno.passo > 0.f))
        throw std::invalid_argument("Percurso ou terreno inválido para a navegação");

    const glm::vec3 origem = terreno.vertices.front().posicao;
    const glm::vec3 limite = terreno.vertices.back().posicao;
    for (const glm::vec3 &p : percurso.amostras) {
        if (!(p.x >= origem.x && p.x <= limite.x && p.z >= origem.z && p.z <= limite.z))
            throw std::invalid_argument("Amostra de navegação fora do terreno");
    }
    std::vector<float> parametros;
    for (std::size_t i = 1; i < percurso.amostras.size(); ++i) {
        const glm::vec3 a = percurso.amostras[i-1], b = percurso.amostras[i];
        const glm::vec3 u = (a-origem)/terreno.passo, v = (b-origem)/terreno.passo;
        parametros.clear();
        if (i == 1) parametros.push_back(0.f);
        cortes(u.x,v.x,parametros);
        cortes(u.z,v.z,parametros);
        cortes(u.x+u.z,v.x+v.z,parametros);
        parametros.push_back(1.f);
        std::sort(parametros.begin(),parametros.end());
        for (float t : parametros) {
            glm::vec3 p = glm::mix(a,b,t);
            p.y = terreno.getHeight(p.x,p.z);
            double passo = pontos.empty() ? 0.0 : glm::distance(p,pontos.back());
            if (!pontos.empty() && passo < 1e-6) continue;
            distancias.push_back(distancias.empty() ? 0.0 : distancias.back()+passo);
            pontos.push_back(p);
        }
    }
    if (pontos.size() < 2)
        throw std::invalid_argument("Percurso sem comprimento");
}

float Navegacao::comprimento() const {
    return static_cast<float>(distancias.back());
}

glm::vec3 Navegacao::posicao(float distancia) const {
    if (!std::isfinite(distancia))
        throw std::invalid_argument("Distância inválida");
    if (distancia <= 0.f) return pontos.front();
    if (distancia >= comprimento()) return pontos.back();
    auto it = std::lower_bound(distancias.begin(),distancias.end(),distancia);
    const std::size_t i = it-distancias.begin();
    const float t = (distancia-distancias[i-1])/(distancias[i]-distancias[i-1]);
    return glm::mix(pontos[i-1],pontos[i],t);
}

Vista Navegacao::vista(float distancia, float velocidade, bool bobbing) const {
    const float d = std::clamp(distancia,0.f,comprimento());
    glm::vec3 olho = posicao(d);
    // Antecipar a próxima curva seguindo o centro do trilho. No fim, usar
    // a última secante para conservar uma direção mesmo quando já se parou.
    auto secante = [&](float alcance) {
        const float fim = std::min(d + alcance, comprimento());
        return posicao(fim) - posicao(fim-alcance);
    };
    // Reduzir a antecipação nas curvas apertadas evita olhar para a berma.
    const glm::vec3 perto = secante(0.6f), longe = secante(3.5f);
    const glm::vec2 a(perto.x,perto.z), b(longe.x,longe.z);
    const float alinhamento = glm::dot(a,b)/std::max(glm::length(a)*glm::length(b),1e-9f);
    const float alcance = glm::mix(1.6f,3.5f,glm::smoothstep(0.65f,0.98f,alinhamento));
    glm::vec3 direcao = secante(alcance);
    if (glm::length(glm::vec2(direcao.x,direcao.z)) < 1e-5f)
        direcao = perto;

    // Fase determinada pela distância, sem relógio independente na pausa.
    // Um ciclo a cada 9 unidades, com amplitude máxima de 0,04 unidades.
    const float amplitude = bobbing ? 0.04f*glm::smoothstep(0.f,14.f,std::abs(velocidade)) : 0.f;
    olho.y += 1.8f + amplitude*std::sin(6.2831853f*d/9.f);
    direcao.y -= 0.22f*glm::length(glm::vec2(direcao.x,direcao.z));
    return {olho, olho + direcao};
}
