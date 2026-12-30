#version 330 core
layout(location=0) in vec3 posicao;
uniform mat4 MVP;

void main() {
    gl_Position = MVP * vec4(posicao, 1.0);
}
