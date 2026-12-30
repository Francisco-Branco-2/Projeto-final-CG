#version 330 core
layout(location=0) in vec3 inicio;
layout(location=1) in vec3 normalInicio;
layout(location=2) in vec2 uv;
layout(location=3) in vec3 fim;
layout(location=4) in vec3 normalFim;
uniform float fase;
uniform float pedal;
uniform float direcaoRoda;
uniform bool bicicleta;
uniform bool primeiraPessoa;
uniform vec3 olhoLocal;
uniform mat4 modelo;
uniform mat4 VP;
out vec3 ponto;
out vec3 localAvatar;
out vec3 N;
out vec2 coordenadas;

void main() {
    // Mesma interpolação na vista da câmara e na vista da fonte de luz.
    vec3 pos = mix(inicio, fim, fase);
    vec3 norm = mix(normalInicio, normalFim, fase);
    // A bicicleta usa cores sem textura. O primeiro atributo UV identifica
    // a peça rígida e o respetivo eixo no modelo exportado do Blender.
    int peca = bicicleta ? int(round(uv.x/256.0)) : 0;
    if (peca > 0) {
        float a = peca < 3 ? fase*6.2831853 : pedal*6.2831853 + 1.5707963;
        mat2 r = mat2(cos(a),sin(a),-sin(a),cos(a));
        vec2 eixo = peca < 3 ? vec2(0.3688,peca==1 ? 0.6125 : -0.6125)
                             : vec2(0.3468,-0.175053);
        if (peca <= 3) {
            pos.yz = eixo + r*(pos.yz-eixo);
            norm.yz = r*norm.yz;
        } else {
            // A plataforma do pedal permanece horizontal.
            vec2 haste = vec2(0,peca==4 ? -0.17 : 0.17);
            pos.yz += r*haste-haste;
        }
    }
    if (bicicleta && peca == 1) {
        float c = cos(direcaoRoda), s = sin(direcaoRoda);
        mat2 r = mat2(c,-s,s,c);
        vec2 eixo = vec2(0.0,0.6125);
        pos.xz = eixo + r*(pos.xz-eixo);
        norm.xz = r*norm.xz;
    }
    // Perspetiva próxima: abrir os cotovelos sem deslocar as luvas dos punhos.
    if (primeiraPessoa && !bicicleta) {
        float antebraco = smoothstep(0.0,0.29,0.22-pos.z);
        pos.x += sign(pos.x)*0.38*antebraco;
        pos.y -= 0.39*antebraco;
    }
    vec4 p = modelo * vec4(pos, 1.0);
    if (primeiraPessoa) {
        vec3 eixo = normalize(modelo[0].xyz);
        vec3 v = p.xyz-olhoLocal;
        float a = -0.335;
        p.xyz = olhoLocal + v*cos(a)+cross(eixo,v)*sin(a)+eixo*dot(eixo,v)*(1.0-cos(a));
    }
    ponto = (modelo * vec4(pos,1)).xyz;
    localAvatar = mix(inicio,fim,fase);
    N = mat3(modelo) * norm;
    coordenadas = uv - vec2(256.0*float(peca),0);
    gl_Position = VP * p;
}
