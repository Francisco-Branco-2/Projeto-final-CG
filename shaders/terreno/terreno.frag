#version 330 core
in vec3 N;
in vec3 ponto;
in vec2 coordenadas;
in float visibilidade;
uniform sampler2D relva;
uniform sampler2D terra;
uniform sampler2D rocha;
uniform vec3 olho;
uniform vec2 altitudes;
uniform vec2 origem;
uniform int tipo;
const int VEGETACAO = 1;
const int TRILHO = 2;
out vec4 cor;

// Misturar projeções nos três planos evita esticar a rocha nas escarpas.
vec3 granito(vec3 p, vec3 n) {
    vec3 pesos = n*n;
    pesos *= pesos;
    pesos /= pesos.x + pesos.y + pesos.z;
    return pesos.x*texture(rocha,p.zy).rgb
         + pesos.y*texture(rocha,p.xz).rgb
         + pesos.z*texture(rocha,p.xy).rgb;
}

void main() {
    vec3 n = normalize(N);
    vec3 material;
    float brilho = 0.01;
    if (tipo == VEGETACAO) {
        material = mix(vec3(0.25,0.17,0.08), vec3(0.12,0.32,0.065), coordenadas.x);
        material *= 0.65 + 0.65*coordenadas.y;
        if (coordenadas.x > 1.5) {
            material=mix(vec3(.19,.36,.04),vec3(.59,.72,.12),coordenadas.y);
            n=normalize(vec3(n.x*.4,1,n.z*.4));
        }
    } else {
        // O trilho reserva coordenadas.x para a posição transversal.
        // Reconstruir as UV do solo mantém a mesma textura nas duas margens.
        vec2 uv = tipo == TRILHO ? (ponto.xz - origem) / 6.0 : coordenadas;
        float altitude = (ponto.y-altitudes.x)/max(altitudes.y-altitudes.x,0.001);
        float manchas = texture(terra, uv*0.095).r - 0.667;
        float detalhe = texture(relva, uv*0.43).r - 0.459;
        float declive = 1.0 - n.y + 0.45*manchas + 0.20*detalhe;
        float cume = smoothstep(0.52,0.95,altitude + manchas);
        float pedra = smoothstep(0.085,0.30,declive + 0.15*cume);
        vec3 erva = texture(relva,uv).rgb * mix(vec3(0.81,1.18,0.57),vec3(1.04,1.14,0.66),cume);
        vec3 solo = texture(terra,uv).rgb * vec3(0.84,0.99,1.08);
        vec3 rochaLocal = granito(ponto/4.5, n);
        material = mix(erva,solo,0.78*smoothstep(-0.02,0.18,declive + cume*0.10));
        material = mix(material,rochaLocal,pedra) * (1.0+manchas+detalhe);
        brilho += 0.05*pedra;
        float grao = rochaLocal.r - 0.592;
        vec3 relevo = vec3(grao,detalhe,manchas)*(0.35+0.85*pedra);
        if (tipo == TRILHO) {
            // Escala constante nas curvas e transição gradual para o solo.
            vec3 terraBatida = texture(terra, ponto.xz*0.65).rgb;
            vec3 cascalho = texture(rocha, ponto.xz*1.3).rgb;
            float lateral = abs(coordenadas.x - 0.5);
            float margem = smoothstep(0.20,0.44,lateral + 0.15*(cascalho.r-0.58));
            float faixa = 1.0-smoothstep(0.34+0.18*manchas,0.5,lateral);
            vec3 caminho = mix(terraBatida*vec3(1.4,1.22,1.04),cascalho,0.32*margem);
            material = mix(material,caminho*(1.0-0.35*margem),faixa);
            brilho = mix(brilho,0.008+0.018*margem,faixa);
            vec3 rugosidade = vec3(cascalho.r-0.58,0.0,terraBatida.r-0.667);
            relevo = mix(relevo,rugosidade*(0.25+0.55*margem),faixa);
        }
        n = normalize(n + relevo);
    }

    // Phong com luz lateral quente e ambiente frio. A direção da luz
    // coincide com a utilizada no cálculo de sombras das cristas.
    vec3 luz = normalize(vec3(-1.0,0.53,0.0));
    vec3 vista = normalize(olho - ponto);
    float difusa = max(dot(n,luz),0.0);
    float especular = 0.0;
    if (difusa > 0.0)
        especular = brilho * pow(max(dot(reflect(-luz,n),vista),0.0),24.0);
    vec3 ambiente = vec3(0.32,0.36,0.43);
    vec3 iluminado = material * ambiente + visibilidade * vec3(1.18,1.10,0.93)
                     * (material*difusa + vec3(especular));
    float nevoa = 0.34*smoothstep(18.0,250.0,distance(olho,ponto));
    cor = vec4(mix(iluminado,vec3(0.77,0.81,0.86),nevoa),1.0);
}
