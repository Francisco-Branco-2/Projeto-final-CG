#include "ambiente/estruturas.h"
#include <array>
#include <cmath>
#include <utility>

namespace {
// Peças de revolução para as bases de fixação e o remate do topo.
void anel(Terreno &m, glm::vec3 base, float raio, float altura, float topo, float material) {
    constexpr unsigned lados = 20;
    unsigned inicio = m.vertices.size();
    for (unsigned j = 0; j < lados; ++j) {
        float a = glm::radians(360.f * j / lados);
        glm::vec3 radial(std::cos(a),0,std::sin(a));
        glm::vec3 n = glm::normalize(altura*radial + glm::vec3(0,raio-topo,0));
        m.vertices.push_back({base+raio*radial,n,{material,1}});
        m.vertices.push_back({base+topo*radial+glm::vec3(0,altura,0),n,{material,1}});
        unsigned i = inicio+2*j, k = inicio+2*((j+1)%lados);
        m.indices.insert(m.indices.end(),{i,i+1,k});
        if (topo>0) m.indices.insert(m.indices.end(),{k,i+1,k+1});
    }
}
}

void criarTenda(Terreno &malha, const Terreno &solo, const Referencial &r) {
    std::array<glm::vec3,6> pes;
    for (unsigned i=0; i<pes.size(); ++i) {
        float a = glm::radians(60.f*i);
        glm::vec3 p = r.ponto(3.6f*std::cos(a),0,3.6f*std::sin(a));
        p.y = solo.getHeight(p.x,p.z);
        anel(malha,p-glm::vec3(0,.1f,0),.14f,.155f,.13f,2);
        anel(malha,p+glm::vec3(0,.055f,0),.13f,.025f,.055f,3);
        anel(malha,p+glm::vec3(0,.08f,0),.055f,.085f,0,1);
        pes[i] = p+glm::vec3(0,.13f,0);
    }
    const auto topo = r.ponto(0,3.2f,0);
    anel(malha,topo-glm::vec3(0,.075f,0),.085f,.115f,0,4);

    // Cada pano liga o topo a dois pés. A bainha sobe em arco e
    // recua em direção ao centro, deixando livres as entradas.
    constexpr unsigned colunas=36, linhas=28;
    for (unsigned i=0; i<pes.size(); ++i) {
        const auto a = pes[i], b = pes[(i+1)%pes.size()];
        unsigned inicio = malha.vertices.size();
        malha.vertices.push_back({topo,{0,1,0},{0,1}});
        for (unsigned j=1; j<=linhas; ++j) {
            float t = float(j)/linhas;
            for (unsigned k=0; k<=colunas; ++k) {
                float u = float(k)/colunas;
                float arco = std::pow(4*u*(1-u),.72f);
                glm::vec3 margem = glm::mix(a,b,u);
                glm::vec3 p = glm::mix(topo,margem,t*(1-.46f*arco));
                p.y = glm::mix(topo.y,margem.y+1.68f*arco,t)
                      - (.25f-.14f*arco)*std::sin(glm::radians(180.f*t));
                // Reforço escuro junto à bainha, costuras salientes nos cantos.
                float tom = j==linhas ? .55f : (k==0 || k==colunas ? 1.24f : 1.f);
                malha.vertices.push_back({p,{}, {0,tom}});
                if (k==0) continue;
                unsigned v = malha.vertices.size()-1;
                auto face = [&](unsigned x,unsigned y,unsigned z) {
                    auto &vx=malha.vertices[x], &vy=malha.vertices[y], &vz=malha.vertices[z];
                    auto n=glm::cross(vy.posicao-vx.posicao,vz.posicao-vx.posicao);
                    if (n.y<0) { n=-n; std::swap(y,z); }
                    vx.normal+=n;
                    vy.normal+=n;
                    vz.normal+=n;
                    malha.indices.insert(malha.indices.end(),{x,y,z});
                };
                if (j==1) face(inicio,v-1,v);
                else {
                    unsigned acima = v-colunas-1;
                    face(acima-1,v-1,v);
                    face(acima-1,v,acima);
                }
            }
        }
        for (unsigned j=inicio; j<malha.vertices.size(); ++j)
            malha.vertices[j].normal = glm::normalize(malha.vertices[j].normal);
    }
}
