#version 330 core
uniform mat4 inversa;
out vec3 direcao;

void main() {
    // Um triângulo cobre o ecrã no plano mais distante.
    vec2 cantos[3] = vec2[3](vec2(-1,-1), vec2(3,-1), vec2(-1,3));
    gl_Position = vec4(cantos[gl_VertexID], 1, 1);
    direcao = (inversa * gl_Position).xyz;
}
