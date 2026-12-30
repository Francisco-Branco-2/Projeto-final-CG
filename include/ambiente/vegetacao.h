#pragma once
#include "ambiente/trilho/percurso.h"
#include "ambiente/terreno/terreno.h"

// Uma malha para todos os pinheiros. UV indica o material e a variação de tom.
Terreno criarVegetacao(const Terreno &t, const Percurso &percurso);
