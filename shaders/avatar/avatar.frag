#version 330 core
in vec3 ponto;
in vec3 localAvatar;
uniform bool primeiraPessoa;
in vec3 N;
in vec2 coordenadas;
uniform sampler2D textura;
uniform sampler2D normalMapa;
uniform sampler2D ormMapa;
uniform sampler2DShadow mapaLuz;
uniform mat4 luzVP;
uniform vec3 base;
uniform vec3 olho;
uniform vec3 lanternaPosicao;
uniform vec3 lanternaDirecao;
uniform float lanternaLigada;
uniform float noite;
uniform float sol;
uniform bool temNormal;
uniform bool temORM;
uniform bool bicicleta;
out vec4 cor;

// A base tangente acompanha a deformação da malha em cada fotograma.
vec3 relevo(vec3 n) {
    vec3 dx = dFdx(ponto), dy = dFdy(ponto);
    vec2 ux = dFdx(coordenadas), uy = dFdy(coordenadas);
    vec3 t = cross(dy,n)*ux.x + cross(n,dx)*uy.x;
    vec3 b = cross(dy,n)*ux.y + cross(n,dx)*uy.y;
    float norma = max(dot(t,t),dot(b,b));
    vec3 detalhe = texture(normalMapa,coordenadas).rgb*2.0-1.0;
    if (norma < 1e-18) return n;
    // Os V foram invertidos ao exportar os texels do Blender.
    return normalize(n*detalhe.z + (t*detalhe.x-b*detalhe.y)*inversesqrt(norma));
}

void main() {
    if (primeiraPessoa && !bicicleta && (localAvatar.y > 1.27 || abs(localAvatar.x)<0.235 || localAvatar.z<-.015)) discard;
    vec3 albedo = base*texture(textura,coordenadas).rgb;
    vec3 n = normalize(N);
    if (temNormal) n = relevo(n);
    vec3 vista = normalize(olho-ponto);
    if (dot(n,vista)<0.0) n = -n;
    vec3 material = temORM ? texture(ormMapa,coordenadas).rgb :
                    (bicicleta ? vec3(1,0.43,0.28) : vec3(1,0.63,0.02));
    float oclusao = material.r;
    float rugosidade = clamp(material.g,0.16,1.0);
    float metal = material.b;
    vec3 luz = normalize(vec3(-1,0.53,0));
    vec3 q = (luzVP*vec4(ponto,1)).xyz*0.5+0.5;
    float difusa = max(dot(n,luz),0.0);
    float visibilidade = sol*texture(mapaLuz,q-vec3(0,0,0.0006+0.0015*(1.0-difusa)));
    vec3 meio = normalize(luz+vista);
    float expoente = mix(145.0,7.0,rugosidade*rugosidade);
    float reflexo = pow(max(dot(n,meio),0.0),expoente)*(1.0-rugosidade);
    float fresnel = pow(1.0-max(0.0,dot(n,vista)),4.0);
    vec3 ambiente = mix(vec3(0.21,0.18,0.15),vec3(0.51,0.56,0.63),0.5+0.5*n.y);
    vec3 especular = mix(vec3(0.28),albedo,metal);
    vec3 indireta = albedo*ambiente*oclusao + ambiente*especular*fresnel*0.5;
    vec3 direta = difusa*(albedo*(1.0-0.42*metal)+especular*reflexo*1.9);
    vec3 iluminado = indireta+visibilidade*vec3(1.18,1.10,0.93)*direta;
    if (noite > 0.0) {
        vec3 paraLanterna = ponto-lanternaPosicao;
        float distanciaLanterna = length(paraLanterna);
        float cosinal = dot(normalize(paraLanterna),lanternaDirecao);
        float cone = smoothstep(.72,.92,cosinal);
        float atenuacao = 1.0/(1.0+.045*distanciaLanterna+.004*distanciaLanterna*distanciaLanterna);
        float lanterna = lanternaLigada*cone*atenuacao*lanternaLigada;
        iluminado += lanterna*vec3(1.55,1.48,1.32)*albedo*
                     max(dot(n,normalize(lanternaDirecao)),0.0);
        iluminado *= mix(vec3(.18,.22,.30),vec3(1.),lanternaLigada);
    }
    cor = vec4(iluminado,1.0);
}
