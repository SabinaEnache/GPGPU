#pragma once

#include <vector>
#include "Shape.h"

//true daca obiectele se intersecteaza; simplex ramane completat pentru EPA
bool GJK(const Shape& shapeA, const Shape& shapeB, std::vector<glm::vec3>& simplex);