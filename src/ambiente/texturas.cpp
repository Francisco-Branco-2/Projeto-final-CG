#include "ambiente/texturas.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

GLuint criarTexturaSolo(int material) {
    if (material < 0 || material > 2) throw std::invalid_argument("Material inválido");
    const int lado = 256;
    unsigned char pixels[lado][lado][3];
    std::mt19937 gerador(17 + 25 * material);
    std::uniform_real_distribution<float> ruido(-1.f, 1.f);
    float grelha[64][64];
    for (auto &linha : grelha)
        for (float &v : linha) v = ruido(gerador);

    // Ruído periódico em várias escalas. A última célula liga à primeira
    // para não haver costuras quando o OpenGL repete a textura.
    auto camada = [&](int x, int z, int n) {
        float u = float(x*n)/lado, v = float(z*n)/lado;
        int i = int(u), j = int(v), k = (i+1)%n, l = (j+1)%n;
        u -= i;
        v -= j;
        u = u*u*(3.f-2.f*u);
        v = v*v*(3.f-2.f*v);
        float a = (1-u)*grelha[j][i] + u*grelha[j][k];
        float b = (1-u)*grelha[l][i] + u*grelha[l][k];
        return (1-v)*a + v*b;
    };

    // Relva seca, terra e granito com grãos claros e escuros.
    const int cores[3][3] = {{117,135,68}, {170,120,79}, {151,148,142}};
    for (int z = 0; z < lado; z++) {
        for (int x = 0; x < lado; x++) {
            float manchas = 22*camada(x,z,5) + 15*camada(x,z,17);
            float detalhe = camada(x,z,64);
            float tom = manchas + 12*detalhe + 22*ruido(gerador);
            if (material == 2) {
                tom += 24*detalhe + 28*ruido(gerador);
                if (std::abs(manchas + 4*detalhe) < 1.f) tom -= 22;
            }
            for (int canal = 0; canal < 3; canal++)
                pixels[z][x][canal] = std::clamp(cores[material][canal] + int(tom), 0, 255);
        }
    }

    GLuint textura;
    glGenTextures(1, &textura);
    glBindTexture(GL_TEXTURE_2D, textura);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, lado, lado, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return textura;
}
