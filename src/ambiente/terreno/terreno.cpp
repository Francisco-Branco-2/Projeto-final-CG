#include "ambiente/trilho/percurso.h"
#include "ambiente/terreno/terreno.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
// A escala converte a amplitude do relevo para as mesmas unidades de X e Z.
// Os PGM sem metadados mantêm a escala do terreno original.
void lerComentarios(std::istream &entrada, float &escalaY) {
    while ((entrada >> std::ws).peek() == '#') {
        entrada.get();
        std::string linha, chave, extra;
        std::getline(entrada, linha);
        std::istringstream dados(linha);
        dados >> chave;
        if (chave == "escala_y") {
            if (escalaY >= 0.f || !(dados >> escalaY) || !std::isfinite(escalaY) ||
                escalaY < 0.f || (dados >> extra))
                throw std::runtime_error("Escala vertical do mapa inválida");
        }
    }
}
}

Terreno criarTerreno(const char *ficheiro, bool normaisCPU, bool descida) {
    std::ifstream entrada(ficheiro, std::ios::binary);
    std::string formato;
    int largura, fundo, maximo;
    float escalaY = -1.f;
    if (!(entrada >> formato) || formato != "P5")
        throw std::runtime_error("Esperado um mapa PGM binário (P5)");
    lerComentarios(entrada, escalaY);
    entrada >> largura;
    lerComentarios(entrada, escalaY);
    entrada >> fundo;
    lerComentarios(entrada, escalaY);
    if (!(entrada >> maximo) || (maximo != 255 && maximo != 65535) ||
        largura < 2 || fundo < 2 || largura > 4096 || fundo > 4096)
        throw std::runtime_error("Mapa de alturas inválido");
    // Consumir apenas o fim da linha. O primeiro byte binário pode ser um espaço.
    if (entrada.peek() == '\r') entrada.get();
    if (entrada.get() != '\n') throw std::runtime_error("Cabeçalho PGM inválido");
    if (escalaY < 0.f) escalaY = maximo == 255 ? 40.f : 70.f;

    Terreno terreno;
    terreno.largura = largura;
    terreno.fundo = fundo;
    terreno.vertices.reserve(largura * fundo);
    terreno.indices.reserve(6 * (largura-1) * (fundo-1));
    // Manter os limites do mundo entre -128 e 128 nas duas resoluções.
    float passo = 256.f / (largura-1);
    terreno.passo = passo;
    int bytes = maximo == 255 ? 1 : 2;
    std::vector<unsigned char> linha(largura * bytes);
    for (int z = 0; z < fundo; z++) {
        if (!entrada.read(reinterpret_cast<char *>(linha.data()), linha.size()))
            throw std::runtime_error("Mapa incompleto");
        for (int x = 0; x < largura; x++) {
            int amostra = bytes == 1 ? linha[x] : 256*linha[2*x]+linha[2*x+1];
            float y = escalaY * (float(amostra) / maximo);
            terreno.vertices.push_back({{(x - (largura-1)*0.5f)*passo, y, (z - (fundo-1)*0.5f)*passo},
                                        glm::vec3(0), {x*passo/6, z*passo/6}});
        }
    }

    if (descida && largura >= 256 && largura == fundo) moldarEncosta(terreno);

    // Luz rasante da esquerda. Propagar a sombra das cristas ao longo de cada linha.
    for (int z = 0; z < fundo; z++) {
        float horizonte = 0;
        for (int x = 0; x < largura; x++) {
            Vertice &v = terreno.vertices[z*largura+x];
            horizonte = std::max(v.posicao.y, horizonte - 0.53f*passo);
            v.sol = 1.f - glm::smoothstep(0.f, 1.2f, horizonte-v.posicao.y);
        }
    }

    // Dois triângulos por quadrado, orientados para cima.
    for (int z = 0; z < fundo-1; z++) {
        for (int x = 0; x < largura-1; x++) {
            unsigned a = z*largura + x;
            unsigned b = a + largura;
            terreno.indices.insert(terreno.indices.end(), {a,b,a+1, a+1,b,b+1});
        }
    }

    if (!normaisCPU) return terreno;

    // Somar as normais das faces vizinhas suaviza a iluminação.
    for (size_t i = 0; i < terreno.indices.size(); i += 3) {
        Vertice &a = terreno.vertices[terreno.indices[i]];
        Vertice &b = terreno.vertices[terreno.indices[i+1]];
        Vertice &c = terreno.vertices[terreno.indices[i+2]];
        glm::vec3 n = glm::cross(b.posicao-a.posicao, c.posicao-a.posicao);
        a.normal += n;
        b.normal += n;
        c.normal += n;
    }
    for (Vertice &v : terreno.vertices)
        v.normal = glm::normalize(v.normal);
    return terreno;
}

float Terreno::getHeight(float x, float z) const {
    if (largura < 2 || fundo < 2 || vertices.size() != size_t(largura)*fundo)
        throw std::logic_error("Terreno sem grelha válida");
    if (!std::isfinite(x) || !std::isfinite(z))
        throw std::invalid_argument("Coordenadas inválidas");

    // Passar das coordenadas do mundo para a grelha de espaçamento variável.
    float gx = std::clamp((x - vertices[0].posicao.x)/passo, 0.f, float(largura-1));
    float gz = std::clamp((z - vertices[0].posicao.z)/passo, 0.f, float(fundo-1));
    int coluna = std::min(int(gx), largura-2);
    int linha = std::min(int(gz), fundo-2);
    float u = gx - coluna, v = gz - linha;
    size_t a = size_t(linha)*largura + coluna;
    size_t b = a + largura;

    // A diagonal entre a+1 e b separa os dois planos da célula.
    if (u + v <= 1.f)
        return (1-u-v)*vertices[a].posicao.y + u*vertices[a+1].posicao.y
             + v*vertices[b].posicao.y;
    return (1-v)*vertices[a+1].posicao.y + (1-u)*vertices[b].posicao.y
         + (u+v-1)*vertices[b+1].posicao.y;
}
