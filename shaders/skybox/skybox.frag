#version 330 core
in vec3 direcao;
uniform samplerCube ceu;
uniform float noite;
out vec4 cor;

void main() {
    float h = smoothstep(-0.15,0.46,normalize(direcao).y);
    vec3 dia = mix(texture(ceu,direcao).rgb*vec3(.86,1.,1.1),vec3(.12,.55,.92),h);
    vec3 noiteCor = vec3(.018,.025,.07)+vec3(.03,.05,.12)*max(normalize(direcao).y,0.);
    cor = vec4(mix(dia,noiteCor,noite),1);
}
