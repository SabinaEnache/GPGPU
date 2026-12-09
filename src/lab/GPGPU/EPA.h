#pragma once

#include <vector>
#include "lab/GPGPU/Shape.h"

//se apeleaza dupa GJK, cu simplexul lasat de el
//normal = directia de la A catre B, depth = cat se suprapun
bool EPA(const Shape& shapeA, const Shape& shapeB, const std::vector<glm::vec3>& simplex,
    glm::vec3& normal, float& depth);
