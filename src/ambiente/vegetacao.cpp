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

// O tronco é um prisma e a copa tem camadas de ramos alternados.
void camada(Terreno &m, glm::vec3 base, float raio, float altura, bool copa, float tom) {
    glm::vec3 topo = base + glm::vec3(0, altura, 0);
    glm::vec2 material(copa ? 1.f : 0.f, tom);
    if (copa) {
        // Ramos alternados com borda irregular e ponta pendente.
        auto ramo = [&](int i) {
            float a = glm::radians(15.f*i)+tom*4.f;
            float r = raio*(i%2 ? .54f : .91f+.1f*std::sin(7*a));
            return base + glm::vec3(r*std::cos(a),altura*(i%2 ? .14f : -.09f),r*std::sin(a));
        };
        for(int i=0;i<24;i++) {
            auto a=ramo(i), b=ramo((i+1)%24);
            face(m,a,topo,b,material);
            face(m,base,a,b,material);
        }
        return;
    }
    glm::vec3 pontos[6];
    for (int i = 0; i < 6; i++) {
        float a = glm::radians(60.f * i);
        pontos[i] = raio * glm::vec3(std::cos(a), 0, std::sin(a));
    }
    for (int i = 0; i < 6; i++) {
        glm::vec3 p = pontos[i], q = pontos[(i+1)%6];
        face(m, base+p, topo+p, base+q, material);
        face(m, base+q, topo+p, topo+q, material);
    }
}
}

Vegetacao criarVegetacao(const Terreno &t, const Percurso &percurso) {
    Vegetacao vegetacao;
    Terreno &m = vegetacao.malha;
    auto zonaLivre = [&](float x, float z, float margem) {
        auto distancia = [&](glm::vec3 p) { return glm::length(glm::vec2(x-p.x,z-p.z)); };
        return distancia(percurso.amostras.front()) < 2.4f+margem ||
               distancia(percurso.amostras.back()) < 3.8f+margem;
    };
    // A semente fixa mantém a paisagem igual em cada execução.
    std::mt19937 gerador(42);
    std::uniform_real_distribution<float> sorteio(0.f, 1.f);
    for (int linha = 5; linha < t.fundo-5; linha += 8) {
        for (int coluna = 5; coluna < t.largura-5; coluna += 8) {
            if (sorteio(gerador) < 0.29f) continue;
            const auto &v = t.vertices.at(linha*t.largura + coluna);
            float x = v.posicao.x + 5.f*sorteio(gerador)-2.5f;
            float z = v.posicao.z + 5.f*sorteio(gerador)-2.5f;
            float y = t.getHeight(x,z);
            // Evitar as encostas mais íngremes.
            if (std::abs(t.getHeight(x+1,z)-y) > 0.5f ||
                std::abs(t.getHeight(x,z+1)-y) > 0.5f) continue;
            bool livre=true;
            for(auto p:percurso.amostras) if ((x-p.x)*(x-p.x)+(z-p.z)*(z-p.z)<2.25f) { livre=false; break; }
            if (!livre) continue;
            float h = 2.1f + 3.2f*sorteio(gerador);
            float tom = sorteio(gerador);
            if (zonaLivre(x,z,1.2f)) continue;
            vegetacao.obstaculos.push_back({{x,z}, h*0.21f});
            camada(m, {x,y-0.3f,z}, h*0.022f, h*0.45f+0.3f, false, tom);
            camada(m, {x,y+h*0.24f,z}, h*0.21f, h*0.52f, true, tom);
            camada(m, {x,y+h*0.68f,z}, h*0.135f, h*0.44f, true, tom);
            camada(m, {x,y+h*0.48f,z}, h*0.18f, h*0.52f, true, tom);
            camada(m, {x,y+h*0.68f,z}, h*0.135f, h*0.44f, true, tom);
        }
    }
    // Pequenas touceiras acompanhando as duas margens, com sementes fixas.
    for (size_t i=1;i<percurso.amostras.size();i++) {
        auto a=percurso.amostras[i-1], b=percurso.amostras[i];
        glm::vec3 lado=glm::normalize(glm::cross(glm::vec3(0,1,0),b-a));
        for (int sinal : {-1,1}) for (int j=0;j<10;j++) {
            auto centro=glm::mix(a,b,sorteio(gerador))+lado*(sinal*(1.07f+1.35f*sorteio(gerador)));
            float tom=sorteio(gerador);
            for (int k=0;k<4;k++) {
                float ang=6.283185f*sorteio(gerador);
                glm::vec3 haste(std::cos(ang),0,std::sin(ang));
                auto p=centro+haste*.03f;
                p.y=t.getHeight(p.x,p.z)-.012f;
                if (zonaLivre(p.x,p.z,0.f)) continue;
                auto ponta=p+haste*.052f+glm::vec3(0,.055f+.14f*sorteio(gerador),0);
                auto largura=glm::vec3(haste.z,0,-haste.x)*.012f;
                face(m,p-largura,p+largura,ponta,{2.f,tom});
            }
        }
    }
    return vegetacao;
}
