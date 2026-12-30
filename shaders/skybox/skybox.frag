#version 330 core
in vec3 direcao;
uniform samplerCube ceu;
out vec4 cor;

void main() {
    float h = smoothstep(-0.15,0.46,normalize(direcao).y);
    cor = vec4(mix(texture(ceu,direcao).rgb*vec3(.86,1.,1.1),vec3(.12,.55,.92),h),1);
}
