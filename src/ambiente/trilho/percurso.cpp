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
}

Percurso criarPercurso(const Terreno &terreno, unsigned quantidadeAmostras) {
    if (quantidadeAmostras < 2)
        throw std::invalid_argument("O percurso requer pelo menos duas amostras");

    const LimitesTerreno limites = obterLimites(terreno);
    const std::array<glm::vec2, 32> pontosNormalizados = {{
        {0.0781f, 0.1250f}, {0.0931f, 0.0787f}, {0.1250f, 0.0763f}, {0.1223f, 0.1277f},
        {0.0852f, 0.1648f}, {0.0768f, 0.2018f}, {0.0938f, 0.2160f}, {0.0625f, 0.2555f},
        {0.0781f, 0.3015f}, {0.0854f, 0.3510f}, {0.1343f, 0.3594f}, {0.1868f, 0.3594f},
        {0.2188f, 0.3890f}, {0.2631f, 0.4062f}, {0.3091f, 0.4219f}, {0.3517f, 0.4455f},
        {0.3612f, 0.4825f}, {0.3866f, 0.5196f}, {0.3733f, 0.5469f}, {0.4109f, 0.5828f},
        {0.4480f, 0.6198f}, {0.4854f, 0.6562f}, {0.5313f, 0.6719f}, {0.5837f, 0.6719f},
        {0.6238f, 0.6731f}, {0.6609f, 0.7077f}, {0.7087f, 0.7188f}, {0.7579f, 0.7266f},
        {0.7950f, 0.7637f}, {0.8321f, 0.8008f}, {0.8692f, 0.8379f}, {0.9062f, 0.8750f}
    }};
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
    malha.vertices.reserve(percurso.amostras.size() * 2);
    malha.indices.reserve((percurso.amostras.size() - 1) * 6);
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
            const float y = terreno.getHeight(x, z) + elevacao;
            malha.vertices.push_back({
                {x, y, z}, glm::vec3(0.f, 1.f, 0.f),
                {lado < 0 ? 0.f : 1.f, static_cast<float>(i)}
            });
        }
    }

    for (std::size_t i = 0; i + 1 < percurso.amostras.size(); ++i) {
        const unsigned esquerda = static_cast<unsigned>(2 * i);
        const unsigned direita = esquerda + 1;
        const unsigned proximaEsquerda = esquerda + 2;
        const unsigned proximaDireita = esquerda + 3;
        malha.indices.insert(malha.indices.end(), {
            esquerda, direita, proximaEsquerda,
            direita, proximaDireita, proximaEsquerda
        });
    }
    return malha;
}
