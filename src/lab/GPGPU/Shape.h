#pragma once

#include "components/transform.h"
#include "lab/lab04/transform3D.h"
#include <unordered_map>
#include <glm/glm.hpp>

enum class ShapeType : uint8_t { Cube, Sphere, Cylinder };

// numele mesh-ului din map-ul `meshes` (pentru cand ai nevoie de string)
inline const char* ShapeTypeName(ShapeType t)
{
    switch (t) {
    case ShapeType::Cube:     return "cube";
    case ShapeType::Sphere:   return "sphere";
    case ShapeType::Cylinder: return "cylinder";
    }
    return NULL;
}

class Shape {
public:
    ShapeType type;
    glm::vec3 centerPosition;
    float length; // cub: latura; sfera/cilindru: diametrul
    glm::vec3 velocity;
    int weight;

    Shape() : type(ShapeType::Cube), centerPosition(0), length(1.0f), velocity(0), weight(1) {}

    Shape(ShapeType t, glm::vec3 pos, float len, glm::vec3 vel, int w)
        : type(t), centerPosition(pos), length(len), velocity(vel), weight(w) {
    }
};


//punctul cel mai indepartat de centrul obiectului intr-o directie
glm::vec3 SupportShape(Shape shape, glm::vec3 direction);

//punctul suport al diferentei Minkowski A - B
glm::vec3 MinkowskiDifference(Shape a, Shape b, glm::vec3 direction);
