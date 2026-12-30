#include "ambiente/texturas.h"
#include <cmath>
#include <random>
#include <stdexcept>

GLuint criarTexturaSolo(int material) {
    if (material < 0 || material > 2) throw std::invalid_argument("Material inválido");
    const int lado = 128;
    unsigned char pixels[lado][lado][3];
    std::mt19937 gerador(17 + 25 * material);
    std::uniform_int_distribution<int> ruido(-22, 22);

    // Cores RGB da relva, da terra e da rocha.
    const int cores[3][3] = {{107,143,64}, {164,116,74}, {146,143,137}};
    for (int z = 0; z < lado; z++) {
        for (int x = 0; x < lado; x++) {
            // O mesmo desvio nos canais RGB preserva a cor de base.
            int tom = ruido(gerador);
            if (material == 2) {
                float u = 6.283185f*x/lado, v = 6.283185f*z/lado;
                tom += int(6*std::sin(3*u + 5*v + 3*std::sin(4*v+2*u)) + 4*std::cos(7*u-3*v));
            }
            for (int canal = 0; canal < 3; canal++)
                pixels[z][x][canal] = cores[material][canal] + tom;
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
