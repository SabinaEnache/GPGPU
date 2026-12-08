#include <random>

#include <vector>
#include <string>
#include <iostream>
#include "components/simple_scene.h"
#include "components/transform.h"
#include "lab/lab04/transform3D.h"


Mesh* CreateMesh(const char* name, const std::vector<VertexFormat>& vertices, const std::vector<unsigned int>& indices, std::unordered_map<std::string, Mesh*>& meshes);

void DrawQuad(std::unordered_map<std::string, Mesh*>& meshes);

void DrawCube(std::unordered_map<std::string, Mesh*>& meshes);

void DrawSphere(std::unordered_map<std::string, Mesh*>& meshes);

void DrawCylinder(std::unordered_map<std::string, Mesh*>& meshes);


