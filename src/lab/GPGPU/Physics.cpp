#pragma once

#include "Physics.h"
#include "GJK.h"
#include "EPA.h"

#include <algorithm>
#include <cmath>
#include <utility>

float gravity = 9.81f;
int bigCubeLength = 20;
float restitution = 0.3f;
float friction = 0.4f;

static glm::vec3 Friction(const glm::vec3& sliding, float maxChange)
{
    float speed = glm::length(sliding);
    if (speed <= maxChange) return -sliding; //se opreste de tot
    return -sliding * (maxChange / speed);
}

void BuildPairs(std::vector<Shape>& shapes, std::vector<std::pair<int, int>>& pairs,
    std::vector<int>& cellOf, std::vector<int>& cellStart, std::vector<int>& cellItems)
{
    const int n = (int)shapes.size();
    pairs.clear();
    if (n < 2) return;

    float maxLen = 0.f;
    for (const Shape& s : shapes) maxLen = std::max(maxLen, s.length);

    const int dim = std::max(1, (int)(bigCubeLength / maxLen));
    const float cellSize = bigCubeLength / dim;          // >= maxLen
    const float origin = -bigCubeLength * 0.5f;
    auto coord = [&](float v) {
        return glm::clamp((int)std::floor((v - origin) / cellSize), 0, dim - 1);
        };

    // counting sort: obiectele grupate pe celule
    cellOf.resize(n);
    cellStart.assign(dim * dim * dim + 1, 0);
    for (int i = 0; i < n; i++) {
        const glm::vec3& p = shapes[i].centerPosition;
        cellOf[i] = (coord(p.x) * dim + coord(p.y)) * dim + coord(p.z);
        cellStart[cellOf[i] + 1]++;
    }
    for (size_t c = 1; c < cellStart.size(); c++) cellStart[c] += cellStart[c - 1];

    cellItems.resize(n);
    std::vector<int> cursor(cellStart.begin(), cellStart.end() - 1);
    for (int i = 0; i < n; i++) cellItems[cursor[cellOf[i]]++] = i;

    // fiecare obiect se uita doar in cele 27 de celule din jur
    for (int i = 0; i < n; i++) {
        int c = cellOf[i];
        int cz = c % dim, cy = (c / dim) % dim, cx = c / (dim * dim);
        for (int dx = -1; dx <= 1; dx++)
            for (int dy = -1; dy <= 1; dy++)
                for (int dz = -1; dz <= 1; dz++) {
                    int nx = cx + dx, ny = cy + dy, nz = cz + dz;
                    if (nx < 0 || ny < 0 || nz < 0 || nx >= dim || ny >= dim || nz >= dim) continue;
                    int nc = (nx * dim + ny) * dim + nz;
                    for (int k = cellStart[nc]; k < cellStart[nc + 1]; k++) {
                        int j = cellItems[k];
                        if (j > i) pairs.emplace_back(i, j);
                    }
                }
    }
}

//tine obiectul in interiorul cubului mare si anuleaza viteza spre perete
void KeepInside(Shape& shape)
{
    float limit = bigCubeLength / 2 - shape.length / 2;

    for (int axis = 0; axis < 3; axis++)
    {
        if (shape.centerPosition[axis] < -limit)
        {
            shape.centerPosition[axis] = -limit;
            shape.velocity[axis] = std::max(shape.velocity[axis], 0.0f);
        }
        if (shape.centerPosition[axis] > limit)
        {
            shape.centerPosition[axis] = limit;
            shape.velocity[axis] = std::min(shape.velocity[axis], 0.0f);
        }
    }
}

//separa doua obiecte care se suprapun si le corecteaza vitezele (mase egale)
void ResolveCollision(Shape& a, Shape& b)
{
    //test rapid: daca nici cutiile care le incadreaza nu se ating, nu mai rulam GJK
    glm::vec3 delta = glm::abs(b.centerPosition - a.centerPosition);
    float reach = (a.length + b.length) / 2;
    if (delta.x > reach || delta.y > reach || delta.z > reach) return;

    glm::vec3 normal; //de la A catre B
    float depth;
    static std::vector<glm::vec3> simplex;
    if (!GJK(a, b, simplex) || !EPA(a, b, simplex, normal, depth)) return;

    //1 = obiectul se poate misca, 0 = e pe podea si e impins in ea
    float floorY = -bigCubeLength / 2 + 0.001f;
    float moveA = (normal.y > 0.7f && a.centerPosition.y - a.length / 2 <= floorY) ? 0.0f : 1.0f;
    float moveB = (normal.y < -0.7f && b.centerPosition.y - b.length / 2 <= floorY) ? 0.0f : 1.0f;
    float total = moveA + moveB;
    if (total == 0) return;

    //corectam pozitiile
    glm::vec3 correction = normal * (depth / total);
    a.centerPosition -= correction * moveA;
    b.centerPosition += correction * moveB;

    //corectam vitezele doar daca obiectele se apropie
    float approach = glm::dot(b.velocity - a.velocity, normal);
    if (approach >= 0) return;

    //la viteze mici nu mai ricosam, altfel obiectele asezate tremura
    float bounce = approach < -1.0f ? restitution : 0.0f;
    glm::vec3 impulse = normal * (-(1 + bounce) * approach / total);
    a.velocity -= impulse * moveA;
    b.velocity += impulse * moveB;

    glm::vec3 relative = b.velocity - a.velocity;
    glm::vec3 sliding = relative - normal * glm::dot(relative, normal);
    glm::vec3 change = Friction(sliding, friction * glm::length(impulse) * total) / total;
    a.velocity -= change * moveA;
    b.velocity += change * moveB;
}