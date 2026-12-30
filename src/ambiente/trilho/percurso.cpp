#include "ambiente/estruturas.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/trilho/spline.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace {
struct LimitesTerreno {
    float minimoX, maximoX, minimoZ, maximoZ;
};

LimitesTerreno obterLimites(const Terreno &terreno) {
    if (terreno.largura < 2 || terreno.fundo < 2 ||
        !std::isfinite(terreno.passo) || terreno.passo <= 0.f ||
        terreno.vertices.size() != std::size_t(terreno.largura) * terreno.fundo)
        throw std::logic_error("Terreno sem grelha válida");

    const LimitesTerreno limites = {
        terreno.vertices.front().posicao.x,
        terreno.vertices[terreno.largura - 1].posicao.x,
        terreno.vertices.front().posicao.z,
        terreno.vertices[std::size_t(terreno.fundo - 1) * terreno.largura].posicao.z
    };
    if (!std::isfinite(limites.minimoX) || !std::isfinite(limites.maximoX) ||
        !std::isfinite(limites.minimoZ) || !std::isfinite(limites.maximoZ) ||
        limites.minimoX >= limites.maximoX || limites.minimoZ >= limites.maximoZ)
        throw std::logic_error("Limites do terreno inválidos");
    return limites;
}

// Coordenadas na grelha (coluna, linha) seguidas de (u, v) da faixa.
// O recorte é feito em dupla precisão para alinhar as arestas comuns.
using Ponto = glm::dvec4;
using Poligono = std::vector<Ponto>;

// Sutherland-Hodgman: conservar a parte do polígono em ax + bz >= c.
// Interpolar as UV juntamente com a posição evita costuras no material.
Poligono recortar(const Poligono &entrada, double a, double b, double c) {
    if (entrada.empty()) return {};
    Poligono resultado;
    resultado.reserve(entrada.size() + 1);
    Ponto anterior = entrada.back();
    double d0 = a * anterior.x + b * anterior.y - c;
    for (const Ponto &atual : entrada) {
        const double d1 = a * atual.x + b * atual.y - c;
        if (d0 * d1 < 0.0)
            resultado.push_back(glm::mix(anterior, atual, d0 / (d0 - d1)));
        if (d1 >= 0.0) resultado.push_back(atual);
        anterior = atual;
        d0 = d1;
    }
    return resultado;
}

void projetar(MalhaPercurso &malha, const Terreno &t, const Poligono &parte, float elevacao) {
    if (parte.size() < 3) return;
    const auto &origem = t.vertices.front().posicao;
    const unsigned inicio = static_cast<unsigned>(malha.vertices.size());
    for (const Ponto &p : parte) {
        const float x = origem.x + p.x * t.passo;
        const float z = origem.z + p.y * t.passo;
        malha.vertices.push_back({{x, t.getHeight(x,z) + elevacao, z},
                                  {0.f, 1.f, 0.f}, glm::vec2(p.z, p.w)});
    }
    // Cada parte é convexa e pertence a um único plano do terreno.
    for (unsigned i = inicio + 1; i + 1 < malha.vertices.size(); ++i) {
        const auto &a = malha.vertices[inicio].posicao;
        const auto &b = malha.vertices[i].posicao;
        const auto &c = malha.vertices[i+1].posicao;
        const float orientacao = glm::cross(b-a, c-a).y;
        if (orientacao > 0.f) malha.indices.insert(malha.indices.end(), {inicio, i, i+1});
        if (orientacao < 0.f) malha.indices.insert(malha.indices.end(), {inicio, i+1, i});
    }
}

void adaptarTriangulo(MalhaPercurso &malha, const Terreno &t, const Poligono &tri, float elevacao) {
    const auto minimo = glm::min(tri[0], glm::min(tri[1], tri[2]));
    const auto maximo = glm::max(tri[0], glm::max(tri[1], tri[2]));
    // Em cada célula, usar a mesma diagonal que Terreno::getHeight.
    for (int j = int(minimo.y); j <= int(maximo.y) && j < t.fundo-1; ++j) {
        for (int i = int(minimo.x); i <= int(maximo.x) && i < t.largura-1; ++i) {
            auto parte = recortar(tri, 1, 0, i);
            parte = recortar(parte, 0, 1, j);
            projetar(malha, t, recortar(parte, -1, -1, -(i+j+1)), elevacao);

            parte = recortar(tri, -1, 0, -(i+1));
            parte = recortar(parte, 0, -1, -(j+1));
            projetar(malha, t, recortar(parte, 1, 1, i+j+1), elevacao);
        }
    }
}
}

Percurso criarPercurso(const Terreno &terreno, unsigned quantidadeAmostras) {
    if (quantidadeAmostras < 2)
        throw std::invalid_argument("O percurso requer pelo menos duas amostras");

    const LimitesTerreno limites = obterLimites(terreno);
    // Entrada ondulada, duas curvas em gancho e saída pelo vale.
    const std::vector<glm::vec2> pontosNormalizados = {
        {.214f,.23f},{.228f,.251f},{.236f,.276f},{.259f,.29f},{.27f,.317f},
        {.295f,.33f},{.31f,.355f},{.343f,.372f},{.39f,.375f},{.45f,.40f},
        {.52f,.417f},{.58f,.44f},{.65f,.465f},{.705f,.46f},{.75f,.45f},
        {.772f,.455f},{.788f,.47f},{.794f,.492f},{.788f,.513f},{.77f,.526f},
        {.745f,.529f},{.69f,.522f},{.62f,.519f},{.55f,.539f},{.49f,.541f},
        {.42f,.526f},{.36f,.531f},{.31f,.544f},{.269f,.54f},{.245f,.544f},
        {.226f,.561f},{.218f,.583f},{.222f,.602f},{.238f,.615f},{.263f,.621f},
        {.32f,.624f},{.37f,.631f},{.403f,.651f},{.43f,.69f},{.472f,.721f},
        {.496f,.755f},{.515f,.80f}
    };
    std::vector<glm::vec2> pontosControlo;
    pontosControlo.reserve(pontosNormalizados.size());
    for (const glm::vec2 &ponto : pontosNormalizados) {
        pontosControlo.emplace_back(
            limites.minimoX + ponto.x * (limites.maximoX - limites.minimoX),
            limites.minimoZ + ponto.y * (limites.maximoZ - limites.minimoZ));
    }

    const Spline spline(pontosControlo);
    std::vector<glm::vec3> amostras;
    amostras.reserve(quantidadeAmostras);
    for (unsigned i = 0; i < quantidadeAmostras; ++i) {
        const float t = static_cast<float>(i) / (quantidadeAmostras - 1);
        glm::vec2 posicao = spline.posicao(t);
        posicao.x = std::clamp(posicao.x, limites.minimoX, limites.maximoX);
        posicao.y = std::clamp(posicao.y, limites.minimoZ, limites.maximoZ);
        amostras.emplace_back(posicao.x, terreno.getHeight(posicao.x, posicao.y), posicao.y);
    }

    return {std::move(pontosControlo), std::move(amostras)};
}

MalhaPercurso criarMalhaPercurso(const Terreno &terreno, const Percurso &percurso,
                                 float largura, float elevacao) {
    if (percurso.amostras.size() < 2)
        throw std::invalid_argument("A malha do percurso requer pelo menos duas amostras");
    if (!std::isfinite(largura) || largura <= 0.f ||
        !std::isfinite(elevacao) || elevacao < 0.f)
        throw std::invalid_argument("Dimensoes da malha do percurso invalidas");

    const LimitesTerreno limites = obterLimites(terreno);
    MalhaPercurso malha;
    std::array<Ponto, 2> anteriorFaixa{}, faixa{};
    const float meiaLargura = largura * 0.5f;

    for (std::size_t i = 0; i < percurso.amostras.size(); ++i) {
        const std::size_t anterior = i == 0 ? i : i - 1;
        const std::size_t seguinte = i + 1 == percurso.amostras.size() ? i : i + 1;
        const glm::vec2 direcao(
            percurso.amostras[seguinte].x - percurso.amostras[anterior].x,
            percurso.amostras[seguinte].z - percurso.amostras[anterior].z);
        const float comprimento = glm::length(direcao);
        if (!std::isfinite(comprimento) || comprimento <= 1e-6f)
            throw std::invalid_argument("Amostras consecutivas do percurso coincidentes");

        const glm::vec2 lateral(-direcao.y / comprimento, direcao.x / comprimento);
        for (int lado = -1; lado <= 1; lado += 2) {
            const float x = std::clamp(
                percurso.amostras[i].x + lado * lateral.x * meiaLargura,
                limites.minimoX, limites.maximoX);
            const float z = std::clamp(
                percurso.amostras[i].z + lado * lateral.y * meiaLargura,
                limites.minimoZ, limites.maximoZ);
            faixa[lado < 0 ? 0 : 1] = Ponto(
                (double(x) - limites.minimoX) / terreno.passo,
                (double(z) - limites.minimoZ) / terreno.passo,
                lado < 0 ? 0.0 : 1.0, double(i));
        }
        if (i > 0) {
            adaptarTriangulo(malha, terreno, {anteriorFaixa[0], anteriorFaixa[1], faixa[0]}, elevacao);
            adaptarTriangulo(malha, terreno, {anteriorFaixa[1], faixa[1], faixa[0]}, elevacao);
        }
        anteriorFaixa = faixa;
    }
    return malha;
}


// Construir uma variante de descida sem modificar o ficheiro de altitudes.
void moldarEncosta(Terreno &t) {
    const auto linha = criarPercurso(t).amostras;
    std::vector<float> arco(linha.size());
    auto plano = [](glm::vec3 v){ return glm::vec2(v.x,v.z); };
    for (size_t i=1;i<linha.size();i++)
        arco[i]=arco[i-1]+glm::distance(plano(linha[i]),plano(linha[i-1]));
    for (auto &v:t.vertices) {
        float z=v.posicao.z, x=v.posicao.x;
        float encosta=31.f-0.21f*z+0.12f*(v.posicao.y-20.f)+1.2f*std::sin(x*.14f+z*.06f);
        v.posicao.y=encosta;
    }
    std::vector<float> original;
    for (const auto &v:t.vertices) original.push_back(v.posicao.y);
    // Guardar a projeção mais próxima para escavar o leito e elevar o exterior.
    std::vector<float> perto(t.vertices.size(),1000.f);
    auto origem=plano(t.vertices.front().posicao);
    for (size_t i=1;i<linha.size();++i) {
        auto a=plano(linha[i-1]), b=plano(linha[i]), d=b-a;
        auto u=plano(linha[std::min(i+6,linha.size()-1)])-b;
        auto w=a-plano(linha[i>7?i-7:0]);
        float curva=std::clamp((w.x*u.y-w.y*u.x)/std::max(.001f,glm::length(u)*glm::length(w))*2.f,-1.f,1.f);
        glm::ivec2 lo=(glm::min(a,b)-origem-10.f)/t.passo;
        glm::ivec2 hi=(glm::max(a,b)-origem+10.f)/t.passo;
        for(int j=std::max(0,lo.y);j<=std::min(hi.y,t.fundo-1);j++)
        for(int k=std::max(0,lo.x);k<=std::min(hi.x,t.largura-1);k++){
            int n=j*t.largura+k;
            auto &v=t.vertices[n].posicao;
            auto q=plano(v)-a;
            float f=glm::clamp(glm::dot(q,d)/glm::dot(d,d),0.f,1.f);
            float r=glm::length(q-f*d);
            if(r>=perto[n] || r>=10.f) continue;
            perto[n]=r;
            float s=glm::mix(arco[i-1],arco[i],f);
            float lado=(d.x*q.y-d.y*q.x)/glm::length(d);
            float berma=glm::smoothstep(.15f,1.35f,r)*(.09f+.45f*std::max(0.f,-curva*glm::sign(lado)));
            float altura=45.f-30.f*s/arco.back()+.13f*std::sin(s*.42f)+berma;
            // A mistura com a encosta é feita após determinar a distância mínima.
            v.y=glm::mix(altura,original[n],glm::smoothstep(1.35f,10.f,r));
        }
    }

    // A plataforma e a rampa fazem parte do próprio solo. Assim, as rodas,
    // a câmara e a iluminação usam a mesma superfície que o desenho.
    const Referencial partida(linha.front(),linha[1]-linha.front());
    for (auto &v : t.vertices) {
        auto d = v.posicao - partida.centro;
        float x = std::abs(glm::dot(d,partida.lateral));
        float z = glm::dot(d,partida.frente);
        float peso = (1.f-glm::smoothstep(1.7f,3.3f,x))*glm::smoothstep(-3.6f,-1.8f,z);
        float rampa = glm::smoothstep(1.35f,4.35f,z);
        v.posicao.y = glm::mix(v.posicao.y,45.68f,peso*(1.f-rampa));
        float distancia = glm::distance(plano(v.posicao),plano(linha.back()));
        v.posicao.y = glm::mix(15.f,v.posicao.y,glm::smoothstep(4.1f,8.f,distancia));
    }
}
