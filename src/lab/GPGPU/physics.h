#pragma once

#include <vector>
#include "Shape.h"

extern float gravity;
extern int bigCubeLength;   //latura cubului mare, centrat in origine
extern float restitution;
extern float friction;



void BuildPairs(std::vector<Shape>& shapes, std::vector<std::pair<int, int>> &pairs, std::vector<int> &cellOf, std::vector<int> &cellStart, std::vector<int> &cellItems);

void KeepInside(Shape& shape);

void ResolveCollision(Shape& a, Shape& b);
