#version 330 core
in vec3 direcao;
uniform samplerCube ceu;
out vec4 cor;

void main() {
    cor = texture(ceu, direcao);
}
