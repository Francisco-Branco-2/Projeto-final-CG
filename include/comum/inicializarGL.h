#pragma once
#include <GL/glew.h>
#include <stdexcept>
#include <string>

// Chamar depois de tornar o contexto OpenGL atual.
inline void inicializarGL() {
    glewExperimental = GL_TRUE;
    GLenum erro = glewInit();

    // Em Wayland/EGL pode não existir GLX, mesmo com OpenGL já carregado.
    if (erro != GLEW_OK && erro != GLEW_ERROR_NO_GLX_DISPLAY) {
        const char *mensagem = reinterpret_cast<const char *>(glewGetErrorString(erro));
        throw std::runtime_error("GLEW (" + std::to_string(erro) + "): " + mensagem);
    }
    if (!glGetString(GL_VERSION) || !GLEW_VERSION_3_3 || !glGenVertexArrays || !glCreateShader)
        throw std::runtime_error("OpenGL 3.3 indisponível após glewInit (código " +
                                 std::to_string(erro) + ")");
}
