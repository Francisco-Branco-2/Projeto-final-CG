#include "ambiente/estruturas.h"
#include <algorithm>

namespace {
enum Acabamento { VERMELHO, BORDO, GRAFITE, PRATA, ESCARLATE };

// Caixa com chanfros nas doze arestas e nos oito cantos. As normais
// são transformadas pelo mesmo referencial ortonormal que a cabine.
void painel(Terreno &malha, const Referencial &r, glm::vec3 centro,
            glm::vec3 dimensoes, Acabamento cor, float chanfro = .008f) {
    using glm::vec3;
    vec3 meio = dimensoes * .5f;
    float b = std::min({chanfro, .8f*meio.x, .8f*meio.y, .8f*meio.z});
    vec3 interior = meio - vec3(b);
    auto face = [&](vec3 normal, std::initializer_list<vec3> pontos) {
        vec3 n = glm::normalize(r.lateral*normal.x + vec3(0,normal.y,0) + r.frente*normal.z);
        unsigned i = malha.vertices.size();
        for (auto v : pontos) {
            v += centro;
            malha.vertices.push_back({r.ponto(v.x,v.y,v.z), n, {float(cor),1.f}});
        }
        // Orientar também os polígonos espelhados para o exterior.
        const auto &p = malha.vertices;
        vec3 a = p[i+1].posicao-p[i].posicao, c = p[i+2].posicao-p[i].posicao;
        bool inverter = glm::dot(glm::cross(a,c),n)<0.f;
        for (unsigned j=2; j<pontos.size(); ++j) {
            unsigned u=i+j-1, v=i+j;
            if (inverter) std::swap(u,v);
            malha.indices.insert(malha.indices.end(),{i,u,v});
        }
    };
    for (int i=0; i<3; ++i) {
        vec3 x(0), y(0), z(0);
        x[i]=1; y[(i+1)%3]=1; z[(i+2)%3]=1;
        for (float s : {-1.f,1.f}) {
            vec3 p = s*x*meio, u = y*interior, v = z*interior;
            face(s*x,{p-u-v,p+u-v,p+u+v,p-u+v});
            for (float t : {-1.f,1.f}) {
                vec3 q = (s*x+t*y)*interior;
                vec3 a = q+s*b*x, c = q+t*b*y;
                face(s*x+t*y,{a-v,c-v,c+v,a+v});
            }
        }
    }
    for (float x : {-1.f,1.f})
        for (float y : {-1.f,1.f})
            for (float z : {-1.f,1.f}) {
                vec3 p = vec3(x,y,z)*interior;
                face({x,y,z},{p+vec3(x*b,0,0),p+vec3(0,y*b,0),p+vec3(0,0,z*b)});
            }
}
}

void criarPartida(Terreno &malha, const Terreno &solo, const Referencial &r) {
    // Deixar os dois portais abertos para a passagem da câmara e da bicicleta.
    for (float lado : {-1.f,1.f}) {
        float x = lado*1.15f;
        for (float z : {-1.35f,1.35f}) {
            auto pe = r.ponto(x,0,z);
            float base = std::min(-.6f,solo.getHeight(pe.x,pe.z)-r.centro.y-.1f);
            painel(malha,r,{x,(1.65f+base)*.5f,z},{.25f,1.65f-base,.29f},VERMELHO,.025f);
            painel(malha,r,{x,-.06f,z},{.27f,.38f,.31f},GRAFITE);
            painel(malha,r,{x,.155f,z},{.26f,.05f,.30f},BORDO);
            // Filete na face interior da moldura.
            painel(malha,r,{lado*1.024f,.91f,z},{.009f,1.45f,.045f},ESCARLATE);
        }
        // Guarda inferior e vão lateral aberto com corrimão e travessa superior.
        painel(malha,r,{x,.12f,0},{.105f,1.02f,2.44f},VERMELHO);
        painel(malha,r,{x,.65f,0},{.13f,.052f,2.44f},GRAFITE);
        painel(malha,r,{x,.681f,0},{.105f,.014f,2.44f},PRATA);
        painel(malha,r,{x,1.57f,0},{.115f,.18f,2.44f},BORDO);
        for (float face : {-1.f,1.f}) {
            painel(malha,r,{x+face*.053f,.52f,0},{.012f,.04f,2.40f},ESCARLATE);
            painel(malha,r,{x+face*.053f,.12f,0},{.012f,.12f,2.40f},BORDO);
        }
    }
    // Bandeiras superiores sem inscrições, com rebordo e friso rebaixado.
    for (float s : {-1.f,1.f}) {
        painel(malha,r,{0,1.84f,1.35f*s},{2.55f,.38f,.3f},VERMELHO,.022f);
        painel(malha,r,{0,1.698f,1.502f*s},{2.49f,.035f,.015f},BORDO);
        painel(malha,r,{0,1.967f,1.502f*s},{2.49f,.016f,.015f},ESCARLATE);
        painel(malha,r,{0,1.68f,1.20f*s},{2.08f,.055f,.05f},GRAFITE);
    }
    painel(malha,r,{0,1.88f,0},{2.48f,.24f,2.42f},BORDO);
    painel(malha,r,{0,2.045f,0},{2.59f,.065f,3.04f},ESCARLATE,.014f);
}
