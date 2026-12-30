#pragma once
#include <glm/glm.hpp>
#include <vector>

struct ObstaculoCircular {
    glm::vec2 centro;
    float raio;
};

bool colidiuComObstaculos(glm::vec2 inicio, glm::vec2 fim, float raioMovel,
                         const std::vector<ObstaculoCircular> &obstaculos);
