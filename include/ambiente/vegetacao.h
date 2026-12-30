#pragma once
#include "ambiente/trilho/colisao.h"
#include "ambiente/trilho/percurso.h"
#include "ambiente/terreno/terreno.h"
#include <vector>

struct Vegetacao {
    Terreno malha;
    std::vector<ObstaculoCircular> obstaculos;
};

// Uma malha para todos os pinheiros. UV indica o material e a variação de tom.
Vegetacao criarVegetacao(const Terreno &t, const Percurso &percurso);
