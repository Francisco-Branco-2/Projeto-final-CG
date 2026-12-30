#pragma once
#include <GL/glew.h>
#include "ambiente/terreno/terreno.h"

// Requer OpenGL 4.3 e o programa de terreno.comp já ligado.
void calcularNormaisGPU(Terreno &t, GLuint programa);
