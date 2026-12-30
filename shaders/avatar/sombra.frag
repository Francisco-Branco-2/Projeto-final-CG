#version 330 core
in vec2 uv;
uniform sampler2D mapaCena;
uniform sampler2DShadow mapaLuz;
uniform mat4 inversaVP;
uniform mat4 luzVP;
uniform mat4 inversaModelo;
uniform float sol;
out vec4 cor;

void main() {
    // Reconstituir o ponto real do relevo evita uma sombra plana a flutuar.
    float z = texture(mapaCena,uv).r;
    if (z >= 1.0) discard;
    vec4 pos = inversaVP * vec4(vec3(uv,z)*2.0-1.0,1.0);
    pos /= pos.w;
    vec3 local = (inversaModelo*pos).xyz;
    if (dot(local,local)>36.0) discard;
    vec3 q = (luzVP*pos).xyz*0.5+0.5;
    float sombra = 0.0;
    if (all(greaterThan(q,vec3(0))) && all(lessThan(q,vec3(1)))) {
        vec2 passo = 1.0/vec2(textureSize(mapaLuz,0));
        for (int j=-1;j<=1;++j)
            for (int i=-1;i<=1;++i)
                sombra += 1.0-texture(mapaLuz,q+vec3(vec2(i,j)*passo*1.6,-0.0004));
        sombra *= sol*(1.0-smoothstep(3.9,5.9,length(local)))/9.0;
    }
    // A oclusão sob a bicicleta também se vê em zonas sem sol direto.
    vec3 r = local*vec3(3.5,4.0,1.45);
    float contacto = exp(-dot(r,r));
    cor = vec4(0.018,0.025,0.04,0.43*sombra+0.20*contacto);
}
