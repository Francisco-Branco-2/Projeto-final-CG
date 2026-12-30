#version 330 core
layout(location=0) in vec3 posicao;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=3) in float sol;
out float visibilidade;
uniform mat4 MVP;
out vec3 N;
out vec3 ponto;
out vec2 coordenadas;
void main() {
    gl_Position = MVP * vec4(posicao, 1.0);
    // As posições e normais da malha já estão em coordenadas do mundo.
    visibilidade = sol;
    N = normal;
    ponto = posicao;
    coordenadas = uv;
}
