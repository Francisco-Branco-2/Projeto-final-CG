#version 330 core
in vec3 N;
in vec3 ponto;
in vec2 coordenadas;
in float visibilidade;
uniform sampler2D relva;
uniform sampler2D terra;
uniform sampler2D rocha;
uniform vec3 olho;
uniform bool vegetacao;
out vec4 cor;

void main() {
    vec3 n = normalize(N);
    vec3 material;
    float brilho = 0.02;
    if (vegetacao) {
        material = mix(vec3(0.25,0.17,0.08), vec3(0.16,0.22,0.08), coordenadas.x);
    } else {
        vec2 uv = coordenadas;
        float ruido = texture(terra, uv*0.12).r - 0.64;
        float detalhe = texture(relva, uv*0.48).r - 0.42;
        float declive = 1.0 - n.y + 0.85*ruido + 1.15*detalhe;
        float pedra = smoothstep(0.22,0.38,declive);
        vec3 erva = texture(relva,uv).rgb * vec3(0.76,0.68,0.45);
        vec3 solo = texture(terra,uv).rgb * vec3(0.79,1.05,1.10);
        material = mix(erva,solo,smoothstep(0.04,0.32,declive)*0.82);
        vec3 granito = texture(rocha, uv*vec2(1.7,0.65)).rgb * vec3(1.27,1.24,1.2);
        material = mix(material,granito,pedra) * (1.0+ruido+detalhe);
        brilho += 0.06*pedra;
        // Pequenas irregularidades da pedra, sem alterar a altitude do trilho.
        float grao = texture(rocha, uv*vec2(0.65,0.22)).r - 0.573;
        n = normalize(n + vec3(grao,detalhe,ruido)*(0.5+2.6*pedra));
    }
    // Phong com luz lateral quente e luz ambiente fria.
    vec3 luz = normalize(vec3(-1.0,0.53,0.0));
    vec3 vista = normalize(olho - ponto);
    float difusa = max(dot(n,luz),0.0);
    float especular = 0.0;
    if (difusa > 0.0)
        especular = brilho * pow(max(dot(reflect(-luz,n),vista),0.0),24.0);
    vec3 ambiente = vec3(0.18,0.23,0.34);
    vec3 iluminado = material * ambiente + visibilidade * vec3(1.18,1.10,0.93)
                     * (material*difusa + vec3(especular));
    cor = vec4(mix(iluminado,vec3(0.77,0.81,0.86),0.06*smoothstep(65.,230.,distance(olho,ponto))),1);
}
