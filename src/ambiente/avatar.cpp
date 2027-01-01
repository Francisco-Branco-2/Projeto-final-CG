#include "ambiente/avatar.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
constexpr int resolucao = 512;
// Reservar as unidades 0 a 3 para o solo e o céu.
enum Unidade { COR = 4, LUZ, CENA, NORMAL, ORM };

void compilar(GLuint programa, GLenum tipo, const std::string &nome) {
    std::ifstream entrada("shaders/avatar/"+nome);
    if (!entrada) throw std::runtime_error("Shader em falta: "+nome);
    std::ostringstream dados;
    dados << entrada.rdbuf();
    const std::string texto = dados.str();
    const char *fonte = texto.c_str();
    GLuint shader = glCreateShader(tipo);
    glShaderSource(shader,1,&fonte,nullptr);
    glCompileShader(shader);
    glAttachShader(programa,shader);
    glDeleteShader(shader);
    GLint ok;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char erro[2048];
        glGetShaderInfoLog(shader,sizeof erro,nullptr,erro);
        throw std::runtime_error(nome+": "+erro);
    }
}

void ligar(GLuint &programa, const char *vert, const char *frag) {
    programa = glCreateProgram();
    compilar(programa,GL_VERTEX_SHADER,vert);
    compilar(programa,GL_FRAGMENT_SHADER,frag);
    glLinkProgram(programa);
    GLint ok;
    glGetProgramiv(programa,GL_LINK_STATUS,&ok);
    if (!ok) {
        char erro[2048];
        glGetProgramInfoLog(programa,sizeof erro,nullptr,erro);
        throw std::runtime_error(erro);
    }
}

void textura(int unidade, GLuint id) {
    glActiveTexture(GL_TEXTURE0+unidade);
    glBindTexture(GL_TEXTURE_2D,id);
}

// Os PPM são P6, RGB de 8 bits. A ausência do mapa de cor usa branco
// para que a cor do material continue a funcionar sem textura.
GLuint lerTextura(const std::string &nome, bool opcional) {
    std::ifstream f(nome,std::ios::binary);
    int w=1, h=1;
    std::vector<unsigned char> dados(3,255);
    if (f) {
        std::string tipo;
        int maximo;
        if (!(f >> tipo >> w >> h >> maximo) || tipo!="P6" || maximo!=255 ||
            w<=0 || h<=0 || w>8192 || h>8192 || f.get()!='\n')
            throw std::runtime_error("Textura PPM inválida: "+nome);
        dados.resize(3*w*h);
        if (!f.read(reinterpret_cast<char *>(dados.data()),dados.size()))
            throw std::runtime_error("Textura incompleta: "+nome);
    } else if (opcional) {
        return 0;
    }
    GLuint id;
    glGenTextures(1,&id);
    textura(COR,id);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,dados.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return id;
}

template<class T>
void ler(std::ifstream &f, T *destino, std::size_t n) {
    if (!f.read(reinterpret_cast<char *>(destino),sizeof(T)*n))
        throw std::runtime_error("Dados incompletos no modelo do avatar");
}

void carregar(ModeloAvatar &m, const std::string &nome) {
    const std::string caminho = "assets/avatar/"+nome;
    std::ifstream f(caminho+".bin",std::ios::binary | std::ios::ate);
    if (!f) throw std::runtime_error("Não foi possível abrir "+caminho+".bin");
    const std::size_t tamanho = f.tellg();
    f.seekg(0);
    uint32_t cabecalho[4];
    ler(f,cabecalho,4);
    m.vertices = cabecalho[0];
    const unsigned quantidade = cabecalho[1];
    m.fotogramas = cabecalho[2];
    const unsigned materiais = cabecalho[3];
    // UV, índices e materiais são comuns a todas as poses exportadas.
    if (!m.vertices || !quantidade || quantidade%3 || !m.fotogramas ||
        m.fotogramas>1024 || !materiais || materiais>4096 ||
        tamanho>1024ull*1024*1024 ||
        tamanho!=16+8ull*m.vertices+4ull*quantidade+16ull*materiais+
                 24ull*m.fotogramas*m.vertices)
        throw std::runtime_error("Cabeçalho ou tamanho inválido: "+nome);

    std::vector<float> uv(2*m.vertices);
    std::vector<uint32_t> indices(quantidade);
    ler(f,uv.data(),uv.size());
    ler(f,indices.data(),indices.size());
    if (*std::max_element(indices.begin(),indices.end())>=m.vertices)
        throw std::runtime_error("Índice de vértice inválido: "+nome);

    m.materiais.resize(materiais);
    unsigned restantes = quantidade;
    for (unsigned i=0;i<materiais;++i) {
        auto &mat = m.materiais[i];
        uint32_t n;
        ler(f,&n,1);
        ler(f,glm::value_ptr(mat.cor),3);
        if (n>restantes || n%3) throw std::runtime_error("Índices inválidos: "+nome);
        restantes -= n;
        mat.indices = n;
        const std::string prefixo = caminho+"_"+std::to_string(i);
        mat.textura = lerTextura(prefixo+".ppm",false);
        mat.normal = lerTextura(prefixo+"_normal.ppm",true);
        mat.orm = lerTextura(prefixo+"_orm.ppm",true);
    }
    if (restantes) throw std::runtime_error("Índices sem material: "+nome);

    glGenVertexArrays(1,&m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1,&m.uv);
    glBindBuffer(GL_ARRAY_BUFFER,m.uv);
    glBufferData(GL_ARRAY_BUFFER,uv.size()*sizeof(float),uv.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,0,nullptr);
    glGenBuffers(1,&m.ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(uint32_t),indices.data(),GL_STATIC_DRAW);
    glGenBuffers(1,&m.poses);
    glBindBuffer(GL_ARRAY_BUFFER,m.poses);
    std::vector<float> pose(6*m.vertices);
    const std::size_t bytes = pose.size()*sizeof(float);
    glBufferData(GL_ARRAY_BUFFER,bytes*m.fotogramas,nullptr,GL_STATIC_DRAW);
    for (unsigned i=0;i<m.fotogramas;++i) {
        ler(f,pose.data(),pose.size());
        glBufferSubData(GL_ARRAY_BUFFER,i*bytes,bytes,pose.data());
    }
    for (int i=0;i<5;++i) glEnableVertexAttribArray(i);
    glBindVertexArray(0);
}

void libertar(const ModeloAvatar &m) {
    for (const auto &mat : m.materiais) {
        const GLuint ids[] = {mat.textura,mat.normal,mat.orm};
        glDeleteTextures(3,ids);
    }
    const GLuint buffers[] = {m.uv,m.ebo,m.poses};
    glDeleteBuffers(3,buffers);
    glDeleteVertexArrays(1,&m.vao);
}

void matriz(GLuint programa, const char *nome, const glm::mat4 &valor) {
    glUniformMatrix4fv(glGetUniformLocation(programa,nome),1,GL_FALSE,glm::value_ptr(valor));
}

void inteiro(GLuint programa, const char *nome, int valor) {
    glUniform1i(glGetUniformLocation(programa,nome),valor);
}

void desenhar(const ModeloAvatar &m, GLuint programa, float volta, float direcaoRoda,
              bool soProfundidade) {
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER,m.poses);
    // Mudar os offsets do VBO em vez de reenviar os vértices a cada frame.
    float pose = (volta-std::floor(volta))*m.fotogramas;
    unsigned atual = unsigned(pose)%m.fotogramas;
    glUniform1f(glGetUniformLocation(programa,"fase"),pose-std::floor(pose));
    glUniform1f(glGetUniformLocation(programa,"direcaoRoda"),direcaoRoda);
    for (int i=0;i<2;++i) {
        const unsigned fotograma = (atual+i)%m.fotogramas;
        const std::size_t inicio = std::size_t(fotograma)*m.vertices*6;
        for (int j=0;j<2;++j) {
            const std::size_t offset = (inicio+3*j)*sizeof(float);
            glVertexAttribPointer(i*3+j,3,GL_FLOAT,GL_FALSE,6*sizeof(float),
                                  reinterpret_cast<const void *>(offset));
        }
    }
    std::size_t offset=0;
    for (const auto &mat : m.materiais) {
        if (!soProfundidade) {
            textura(COR,mat.textura);
            textura(NORMAL,mat.normal);
            textura(ORM,mat.orm);
            inteiro(programa,"temNormal",mat.normal!=0);
            inteiro(programa,"temORM",mat.orm!=0);
            glUniform3fv(glGetUniformLocation(programa,"base"),1,glm::value_ptr(mat.cor));
        }
        glDrawElements(GL_TRIANGLES,mat.indices,GL_UNSIGNED_INT,reinterpret_cast<const void *>(offset));
        offset += mat.indices*sizeof(uint32_t);
    }
}

void criarSombras(Avatar &a) {
    glGenTextures(1,&a.mapaCena);
    textura(CENA,a.mapaCena);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glGenTextures(1,&a.mapaLuz);
    textura(LUZ,a.mapaLuz);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,resolucao,resolucao,
                 0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glGenFramebuffers(1,&a.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,a.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,a.mapaLuz,0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    if (!ok) throw std::runtime_error("Falha ao criar o mapa de sombras do avatar");
}
}

Avatar criarAvatar() {
    Avatar a;
    try {
        ligar(a.programa,"avatar.vert","avatar.frag");
        ligar(a.profundidade,"avatar.vert","profundidade.frag");
        ligar(a.sombra,"sombra.vert","sombra.frag");
        carregar(a.ciclista,"ciclista");
        carregar(a.bicicleta,"bicicleta");
        criarSombras(a);
        glUseProgram(a.programa);
        inteiro(a.programa,"textura",COR);
        inteiro(a.programa,"normalMapa",NORMAL);
        inteiro(a.programa,"ormMapa",ORM);
        inteiro(a.programa,"mapaLuz",LUZ);
        glUseProgram(a.sombra);
        inteiro(a.sombra,"mapaLuz",LUZ);
        inteiro(a.sombra,"mapaCena",CENA);
        glUseProgram(0);
        glActiveTexture(GL_TEXTURE0);
    } catch (...) {
        libertarAvatar(a);
        throw;
    }
    return a;
}

void desenharAvatar(const Avatar &a, int largura, int altura, glm::vec3 olho,
                    glm::vec3 alvo, const glm::mat4 &modelo, float voltaRodas,
                    float voltaPedais, float direcaoRoda, float sol, float fov,
                    bool primeiraPessoa, bool noite,
                    glm::vec3 lanternaPosicao, glm::vec3 lanternaDirecao,
                    bool lanternaLigada) {
    if (largura<=0 || altura<=0) return;
    glm::mat4 vp = glm::perspective(glm::radians(fov),float(largura)/altura,0.1f,500.f)
                 * glm::lookAt(olho,alvo,glm::vec3(0,1,0));
    const float escala = glm::length(glm::vec3(modelo[0]));
    const glm::vec3 centro = glm::vec3(modelo*glm::vec4(0,0.8f,0,1));
    const glm::vec3 luz = glm::normalize(glm::vec3(-1,0.53f,0));
    const float r = 1.65f*escala;
    glm::mat4 luzVP = glm::ortho(-r,r,-r,r,0.1f*escala,12.f*escala)
                    * glm::lookAt(centro+luz*(4.f*escala),centro,glm::vec3(0,1,0));

    // Guardar a profundidade da paisagem antes de desenhar a bicicleta.
    textura(CENA,a.mapaCena);
    if (largura!=a.largura || altura!=a.altura) {
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,largura,altura,0,
                     GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        a.largura = largura;
        a.altura = altura;
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,largura,altura);

    // Desenhar apenas os dois modelos a partir da posição do sol.
    glBindFramebuffer(GL_FRAMEBUFFER,a.fbo);
    glViewport(0,0,resolucao,resolucao);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(a.profundidade);
    matriz(a.profundidade,"VP",luzVP);
    matriz(a.profundidade,"modelo",modelo);
    inteiro(a.profundidade,"bicicleta",1);
    glUniform1f(glGetUniformLocation(a.profundidade,"pedal"),voltaPedais);
    desenhar(a.bicicleta,a.profundidade,voltaRodas,direcaoRoda,true);
    inteiro(a.profundidade,"bicicleta",0);
    desenhar(a.ciclista,a.profundidade,voltaPedais,direcaoRoda,true);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glViewport(0,0,largura,altura);

    // Projetar a sombra sobre a cena, sem alterar a sua profundidade.
    glUseProgram(a.sombra);
    textura(LUZ,a.mapaLuz);
    matriz(a.sombra,"inversaVP",glm::inverse(vp));
    matriz(a.sombra,"inversaModelo",glm::inverse(modelo));
    matriz(a.sombra,"luzVP",luzVP);
    glUniform1f(glGetUniformLocation(a.sombra,"sol"),sol);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLES,0,3);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    glUseProgram(a.programa);
    matriz(a.programa,"VP",vp);
    matriz(a.programa,"modelo",modelo);
    matriz(a.programa,"luzVP",luzVP);
    glUniform3fv(glGetUniformLocation(a.programa,"olho"),1,glm::value_ptr(olho));
    glUniform1f(glGetUniformLocation(a.programa,"sol"),sol);
    glUniform1f(glGetUniformLocation(a.programa,"noite"),noite ? 1.f : 0.f);
    glUniform3fv(glGetUniformLocation(a.programa,"lanternaPosicao"),
                 1,glm::value_ptr(lanternaPosicao));
    glUniform3fv(glGetUniformLocation(a.programa,"lanternaDirecao"),
                 1,glm::value_ptr(lanternaDirecao));
    glUniform1f(glGetUniformLocation(a.programa,"lanternaLigada"),
                noite && lanternaLigada ? 1.f : 0.f);
    inteiro(a.programa,"primeiraPessoa",primeiraPessoa);
    glUniform3fv(glGetUniformLocation(a.programa,"olhoLocal"),1,glm::value_ptr(olho));
    inteiro(a.programa,"bicicleta",1);
    glUniform1f(glGetUniformLocation(a.programa,"pedal"),voltaPedais);
    desenhar(a.bicicleta,a.programa,voltaRodas,direcaoRoda,false);
    inteiro(a.programa,"bicicleta",0);
    desenhar(a.ciclista,a.programa,voltaPedais,direcaoRoda,false);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
}

void libertarAvatar(const Avatar &a) {
    glUseProgram(0);
    libertar(a.ciclista);
    libertar(a.bicicleta);
    glDeleteFramebuffers(1,&a.fbo);
    glDeleteTextures(1,&a.mapaLuz);
    glDeleteTextures(1,&a.mapaCena);
    glDeleteProgram(a.programa);
    glDeleteProgram(a.profundidade);
    glDeleteProgram(a.sombra);
}
