#include "ambiente/vegetacao.h"
#include <cmath>
#include <random>

namespace {
void face(Terreno &m, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec2 material) {
    glm::vec3 normal = glm::normalize(glm::cross(b-a, c-a));
    unsigned i = m.vertices.size();
    m.vertices.push_back({a, normal, material});
    m.vertices.push_back({b, normal, material});
    m.vertices.push_back({c, normal, material});
    m.indices.insert(m.indices.end(), {i, i+1, i+2});
}

// O tronco é um prisma e cada camada da copa é uma pirâmide hexagonal.
void camada(Terreno &m, glm::vec3 base, float raio, float altura, bool copa, float tom) {
    glm::vec3 topo = base + glm::vec3(0, altura, 0);
    glm::vec2 material(copa ? 1.f : 0.f, tom);
    glm::vec3 pontos[6];
    for (int i = 0; i < 6; i++) {
        float a = glm::radians(60.f * i);
        pontos[i] = raio * glm::vec3(std::cos(a), 0, std::sin(a));
    }
    for (int i = 0; i < 6; i++) {
        glm::vec3 p = pontos[i], q = pontos[(i+1)%6];
        if (copa) {
            face(m, base+p, topo, base+q, material);
            face(m, base, base+p, base+q, material);
        } else {
            face(m, base+p, topo+p, base+q, material);
            face(m, base+q, topo+p, topo+q, material);
        }
    }
}
}

Terreno criarVegetacao(const Terreno &t) {
    Terreno m;
    // A semente fixa mantém a paisagem igual em cada execução.
    std::mt19937 gerador(42);
    std::uniform_real_distribution<float> sorteio(0.f, 1.f);
    for (int linha = 5; linha < t.fundo-5; linha += 24) {
        for (int coluna = 5; coluna < t.largura-5; coluna += 24) {
            if (sorteio(gerador) < 0.53f) continue;
            const auto &v = t.vertices.at(linha*t.largura + coluna);
            float x = v.posicao.x + 5.f*sorteio(gerador)-2.5f;
            float z = v.posicao.z + 5.f*sorteio(gerador)-2.5f;
            float y = t.getHeight(x,z);
            // Evitar as encostas mais íngremes.
            if (std::abs(t.getHeight(x+1,z)-y) > 0.5f ||
                std::abs(t.getHeight(x,z+1)-y) > 0.5f) continue;
            if (y > 14.f) continue;
            float h = 0.45f + 0.55f*sorteio(gerador);
            float tom = sorteio(gerador);
            camada(m, {x,y-0.3f,z}, h*0.035f, h*0.45f+0.3f, false, tom);
            camada(m, {x,y+h*0.24f,z}, h*0.25f, h*0.52f, true, tom);
            camada(m, {x,y+h*0.48f,z}, h*0.18f, h*0.52f, true, tom);
        }
    }
    return m;
}
