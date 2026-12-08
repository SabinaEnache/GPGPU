#include <string>
#include <unordered_map>
#include <random>
#include "components/simple_scene.h"
#include "components/transform.h"
#include "lab/lab04/transform3D.h"
#include "lab/GPGPU/MeshUtils.h"

using namespace std;

Mesh* CreateMesh(const char* name, const std::vector<VertexFormat>& vertices, const std::vector<unsigned int>& indices, std::unordered_map<std::string, Mesh*>& meshes)
{
    unsigned int VAO = 0;
    // Create the VAO and bind it
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    // Create the VBO and bind it
    unsigned int VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Send vertices data into the VBO buffer
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices[0]) * vertices.size(), &vertices[0], GL_STATIC_DRAW);

    // Create the IBO and bind it
    unsigned int IBO;
    glGenBuffers(1, &IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);

    // Send indices data into the IBO buffer
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices[0]) * indices.size(), &indices[0], GL_STATIC_DRAW);

    // Set vertex position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), 0);

    // Set vertex normal attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), (void*)(sizeof(glm::vec3)));

    // Set texture coordinate attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), (void*)(2 * sizeof(glm::vec3)));

    // Set vertex color attribute
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), (void*)(2 * sizeof(glm::vec3) + sizeof(glm::vec2)));
    // ========================================================================

    // Unbind the VAO
    glBindVertexArray(0);

    // Check for OpenGL errors
    CheckOpenGLError();

    // Mesh information is saved into a Mesh object
    meshes[name] = new Mesh(name);
    meshes[name]->InitFromBuffer(VAO, static_cast<unsigned int>(indices.size()));
    meshes[name]->vertices = vertices;
    meshes[name]->indices = indices;
    return meshes[name];
}

void DrawQuad(std::unordered_map<std::string, Mesh*>& meshes)
{
    vector<VertexFormat> quadVertices
    {
        VertexFormat(glm::vec3(-10, -10, 0.0), glm::vec3(0.7,0.8,0.96)),
        VertexFormat(glm::vec3(10, -10, 0.0), glm::vec3(0.7,0.8,0.96)),
        VertexFormat(glm::vec3(-10, 10, 0.0), glm::vec3(0.7,0.8,0.96)),
        VertexFormat(glm::vec3(10, 10, 0.0), glm::vec3(0.7,0.8,0.96))
    };

    vector<unsigned int> quadIndices
    {
        0, 1, 2,
        1, 3, 2
    };

    CreateMesh("quad", quadVertices, quadIndices, meshes);
}

void DrawCube(std::unordered_map<std::string, Mesh*>& meshes)
{
    vector<VertexFormat> cubeVertices
    {
        VertexFormat(glm::vec3(-0.5, -0.5, 0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(0.5, -0.5, 0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(-0.5, 0.5, 0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(0.5, 0.5, 0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(-0.5, -0.5, -0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(0.5, -0.5, -0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(-0.5, 0.5, -0.5), glm::vec3(0, 0, 1)),
        VertexFormat(glm::vec3(0.5, 0.5, -0.5), glm::vec3(0, 0, 1)),
    };

    vector<unsigned int> cubeIndices
    {
        0, 1, 2,    // indices for first triangle
        1, 3, 2,    // indices for second triangle
        2, 3, 7,
        2, 7, 6,
        1, 7, 3,
        1, 5, 7,
        6, 7, 4,
        7, 5, 4,
        0, 4, 1,
        1, 4, 5,
        2, 6, 4,
        0, 2, 4
    };
    std::cout << "Numarul de vertecsi ai cubului: " << cubeVertices.size() << endl;
    // Create the mesh from the data
    CreateMesh("cube", cubeVertices, cubeIndices, meshes);
}

void DrawSphere(std::unordered_map<std::string, Mesh*>& meshes)
{

    const int sectorCount = 8;
    const int stackCount = 4;
    const float radius = 0.5f;
    const float pi = 3.14f;

    vector<VertexFormat> vertices;
    vector<unsigned int> indices;

    for (int stack = 0; stack <= stackCount; stack++) {
        float stackAngle = -pi / 2.0f + pi * stack / stackCount;
        float y = radius * sin(stackAngle);
        float xz = radius * cos(stackAngle);

        for (int sector = 0; sector <= sectorCount; sector++) {
            float sectorAngle = 2.0f * pi * sector / sectorCount;

            float x = xz * cos(sectorAngle);
            float z = xz * sin(sectorAngle);

            glm::vec3 position(x, y, z);

            vertices.push_back(VertexFormat(position, glm::vec3(1, 1, 0)));
        }
    }

    for (int stack = 0; stack < stackCount; stack++) {
        for (int sector = 0; sector < sectorCount; sector++) {
            unsigned int first = stack * (sectorCount + 1) + sector;
            unsigned int second = first + sectorCount + 1;

            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);

            indices.push_back(first + 1);
            indices.push_back(second);
            indices.push_back(second + 1);
        }
    }
    //std::cout << "Numarul de vertecsi ai sferei: " << vertices.size() << endl;
    CreateMesh("sphere", vertices, indices, meshes);
}

void DrawCylinder(std::unordered_map<std::string, Mesh*>& meshes)
{
    const int sectorCount = 8;
    const float radius = 0.5f;
    const float height = 1.0f;
    const float halfHeight = height / 2.0f;
    const float pi = 3.14f;

    vector<VertexFormat> vertices;
    vector<unsigned int> indices;

    // Side vertices.
    for (int yIndex = 0; yIndex <= 1; yIndex++) {
        float y = yIndex == 0 ? -halfHeight : halfHeight;

        for (int sector = 0; sector <= sectorCount; sector++) {
            float sectorAngle = 2.0f * pi * sector / sectorCount;
            float x = radius * cos(sectorAngle);
            float z = radius * sin(sectorAngle);

            glm::vec3 position(x, y, z);


            vertices.push_back(VertexFormat(position, glm::vec3(1, 0, 0)));
        }
    }

    // Bottom and top center vertices.
    unsigned int bottomCenter = static_cast<unsigned int>(vertices.size());
    vertices.push_back(VertexFormat(
        glm::vec3(0.0f, -halfHeight, 0.0f),
        glm::vec3(1.0f, 0.0f, 0.0f)
    ));

    unsigned int topCenter = static_cast<unsigned int>(vertices.size());
    vertices.push_back(VertexFormat(
        glm::vec3(0.0f, halfHeight, 0.0f),
        glm::vec3(1.0f, 0.0f, 0.0f)
    ));

    // Cylinder side.
    for (int sector = 0; sector < sectorCount; sector++) {
        unsigned int bottomCurrent = sector;
        unsigned int bottomNext = sector + 1;
        unsigned int topCurrent = sectorCount + 1 + sector;
        unsigned int topNext = sectorCount + 1 + sector + 1;

        indices.push_back(bottomCurrent);
        indices.push_back(topCurrent);
        indices.push_back(bottomNext);

        indices.push_back(bottomNext);
        indices.push_back(topCurrent);
        indices.push_back(topNext);
    }

    // Bottom and top caps.
    for (int sector = 0; sector < sectorCount; sector++) {
        unsigned int bottomCurrent = sector;
        unsigned int bottomNext = sector + 1;
        unsigned int topCurrent = sectorCount + 1 + sector;
        unsigned int topNext = sectorCount + 1 + sector + 1;

        indices.push_back(bottomCenter);
        indices.push_back(bottomCurrent);
        indices.push_back(bottomNext);

        indices.push_back(topCenter);
        indices.push_back(topNext);
        indices.push_back(topCurrent);
    }
    //std::cout << "Numarul de vertecsi ai cilindrului: " << vertices.size() << endl;
    // Create the mesh from the data
    CreateMesh("cylinder", vertices, indices, meshes);
}


