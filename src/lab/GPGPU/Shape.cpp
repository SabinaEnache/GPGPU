#pragma once

#include "Shape.h"

// epsilonul de aici este o eroare pt diferente
#define EPS 0.01f

//punctul cel mai indepartat de centrul obiectului intr-o directie
glm::vec3 SupportShape(Shape shape, glm::vec3 direction)
{
    glm::vec3 center = shape.centerPosition;

    switch (shape.type) {
    case ShapeType::Cube:
    {
        float semiinaltime = shape.length / 2;
        return center + glm::vec3(direction.x >= 0 ? semiinaltime : -semiinaltime,
            direction.y >= 0 ? semiinaltime : -semiinaltime,
            direction.z >= 0 ? semiinaltime : -semiinaltime);

    }
    case ShapeType::Sphere:
    {
        float raza = shape.length / 2;
        float len = glm::length(direction);
        if (len < EPS) return center + glm::vec3(raza, 0, 0);
        return center + direction * (raza / len); //nu merge doar center + raza?
    }

    case ShapeType::Cylinder:
    {
        float r = shape.length / 2;
        float hh = shape.length / 2;
        glm::vec3 p = center;
        p.y += (direction.y >= 0 ? hh : -hh);

        glm::vec2 radial(direction.x, direction.z);
        float len = glm::length(radial);
        if (len > EPS) {
            radial = radial / len * r;
            p.x += radial.x;
            p.z += radial.y;
        }
        return p;
    }
    }

    return center;
}

//punctul suport (diferenta dintre cel mai indepartat punct al primei forme intr-o directie si cel mai indepartat punct al celei de-a doua forma in opusul directiei)
glm::vec3 MinkowskiDifference(Shape a, Shape b, glm::vec3 direction)
{
    return SupportShape(a, direction) - SupportShape(b, -direction);
}
