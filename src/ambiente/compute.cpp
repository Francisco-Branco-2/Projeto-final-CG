#include "ambiente/compute.h"
#include <stdexcept>

void calcularNormaisGPU(Terreno &t, GLuint programa) {
    const std::size_t n = t.vertices.size();
    if (t.largura < 2 || t.fundo < 2 || n != std::size_t(t.largura) * t.fundo)
        throw std::invalid_argument("Dimensões de terreno inválidas");

    std::vector<float> alturas(n);
    std::vector<glm::vec4> normais(n);
    for (std::size_t i = 0; i < n; i++)
        alturas[i] = t.vertices[i].posicao.y;

    // As posições 0 e 1 correspondem aos dois blocos std430 do shader.
    GLuint buffers[2];
    glGenBuffers(2, buffers);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffers[0]);
    glBufferData(GL_SHADER_STORAGE_BUFFER, n * sizeof(float), alturas.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, buffers[1]);
    glBufferData(GL_SHADER_STORAGE_BUFFER, n * sizeof(glm::vec4), nullptr, GL_STREAM_READ);

    GLint anterior;
    glGetIntegerv(GL_CURRENT_PROGRAM, &anterior);
    glUseProgram(programa);
    glUniform1f(glGetUniformLocation(programa, "passo"), t.passo);
    glUniform2i(glGetUniformLocation(programa, "tamanho"), t.largura, t.fundo);
    // Arredondar para cima inclui as margens quando a dimensão não é múltipla de 16.
    glDispatchCompute((t.largura + 15) / 16, (t.fundo + 15) / 16, 1);
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, n * sizeof(glm::vec4), normais.data());
    glUseProgram(anterior);
    glDeleteBuffers(2, buffers);

    for (std::size_t i = 0; i < n; i++)
        t.vertices[i].normal = glm::vec3(normais[i]);
}
