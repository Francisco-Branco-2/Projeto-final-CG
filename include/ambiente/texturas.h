#pragma once
#include <GL/glew.h>

// Cria uma textura no contexto ativo. Libertar com glDeleteTextures.
// 0 = relva, 1 = terra, 2 = rocha.
GLuint criarTexturaSolo(int material);
