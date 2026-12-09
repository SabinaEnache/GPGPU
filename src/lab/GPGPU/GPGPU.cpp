#include "lab/GPGPU/GPGPU.h"
#include <stb/stb_image.h>
#include <random>
#include <ctime>
#include <chrono>

#include <vector>
#include <string>
#include <iostream>

#define COLLISION_ITERATIONS 2

using namespace std;
using namespace lab;



GPGPU::GPGPU()
{
}


GPGPU::~GPGPU()
{
}


void GPGPU::DrawCube()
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
    // std::cout << "Numarul de vertecsi ai cubului: " << cubeVertices.size() << endl;
    // Create the mesh from the data
    CreateMesh("cube", cubeVertices, cubeIndices);
}

void GPGPU::DrawSphere()
{

    const int sectorCount = 8;
    const int stackCount = 4;
    const float radius = 0.5f;

    vector<VertexFormat> vertices;
    vector<unsigned int> indices;

    for (int stack = 0; stack <= stackCount; stack++) {
        float stackAngle = -glm::pi<float>() / 2.0f + glm::pi<float>() * stack / stackCount;
        float y = radius * sin(stackAngle);
        float xz = radius * cos(stackAngle);

        for (int sector = 0; sector <= sectorCount; sector++) {
            float sectorAngle = 2.0f * glm::pi<float>() * sector / sectorCount;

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
    CreateMesh("sphere", vertices, indices);
}

void GPGPU::DrawCylinder()
{
    const int sectorCount = 8;
    const float radius = 0.5f;
    const float height = 1.0f;
    const float halfHeight = height / 2.0f;

    vector<VertexFormat> vertices;
    vector<unsigned int> indices;

    // Side vertices.
    for (int yIndex = 0; yIndex <= 1; yIndex++) {
        float y = yIndex == 0 ? -halfHeight : halfHeight;

        for (int sector = 0; sector <= sectorCount; sector++) {
            float sectorAngle = 2.0f * glm::pi<float>() * sector / sectorCount;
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
    CreateMesh("cylinder", vertices, indices);
}


void GPGPU::SpawnShape(Shape shape)
{
    glm::mat4 model = glm::mat4(1);
    model = glm::translate(model, shape.centerPosition);
    model *= glm::scale(glm::mat4(1), glm::vec3(shape.length));
    RenderSimpleMesh(meshes[ShapeTypeName(shape.type)], shaders["LabShader"], model, glm::vec3(1));

}

static glm::vec3 Friction(const glm::vec3& sliding, float maxChange)
{
    float speed = glm::length(sliding);
    if (speed <= maxChange) return -sliding; //se opreste de tot
    return -sliding * (maxChange / speed);
}

void GPGPU::BuildPairs()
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
void GPGPU::KeepInside(Shape& shape)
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
void GPGPU::ResolveCollision(Shape& a, Shape& b)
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


void GPGPU::Init()
{

    // Create a shader program 
    {
        Shader* shader = new Shader("LabShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, "src/lab", "Lab06", "shaders", "LabShader.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, "src/lab", "Lab06", "shaders", "LabShader.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // This is where the mesh info is defined in order to be used later
    {
        DrawCube();
        DrawSphere();
        DrawCylinder();
    }

    // physics
	gravity = 9.81f; 

	// Setting the bounding cube length to 20 for now
	bigCubeLength = 20;

    restitution = 0.3f;
    friction = 0.4f;

	// Framerate timer initialization
    double lastTime = glfwGetTime();
    int nbFrames = 0;

    std::vector<glm::vec3> simplex = {};
    glm::vec3 direction = glm::vec3(0);
}

Texture2D* GPGPU::LoadTexture(const char* imagePath)
{
    int width, height, channels;
    unsigned char* imageData = stbi_load(imagePath, &width, &height, &channels, 0);

    return CreateTexture(width, height, channels, imageData);
}

Texture2D* GPGPU::CreateTexture(unsigned int width, unsigned int height,
    unsigned int channels, unsigned char* data)
{
    GLuint textureID = 0;
    unsigned int size = width * height * channels;

    // TODO(student): Generate and bind the new texture ID
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    if (GLEW_EXT_texture_filter_anisotropic) {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4);
    }
    // TODO(student): Set the texture parameters (MIN_FILTER and MAG_FILTER) using glTexParameteri
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    CheckOpenGLError();


    // TODO(student): Use the "glTexImage2D" directive to load the information
    // into the graphics processor's memory. Use the correct format based on
    // the number of components:
    //   - 1 color channel - GL_RED
    //   - 2 color channels - GL_RG
    //   - 3 color channels - GL_RGB
    //   - 4 color channels - GL_RGBA
    GLint internalFormat[] = { GL_NONE, GL_RED, GL_RG, GL_RGB, GL_RGBA };
    GLint pixelFormat[] = { GL_NONE, GL_RED, GL_RG, GL_RGB, GL_RGBA };

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat[channels], width, height, 0, pixelFormat[channels], GL_UNSIGNED_BYTE, data);

    // TODO(student): Generate texture mip-maps
    glGenerateMipmap(GL_TEXTURE_2D);

    CheckOpenGLError();

    // Save the texture into a wrapper Texture2D class for using easier later during rendering phase
    Texture2D* texture = new Texture2D();
    texture->Init(textureID, width, height, channels);

    SAFE_FREE_ARRAY(data);
    return texture;
}

Mesh* GPGPU::CreateMesh(const char* name, const std::vector<VertexFormat>& vertices, const std::vector<unsigned int>& indices)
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


void GPGPU::FrameStart()
{
    // Clears the color buffer (using the previously set color) and depth buffer
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::ivec2 resolution = window->GetResolution();
    // Sets the screen area where to draw
    glViewport(0, 0, resolution.x, resolution.y);
}

void GPGPU::Update(float deltaTimeSeconds)
{
    for each(const auto& shape in shapes)
    {
        SpawnShape(shape);
    }

    // start aici ca sa masuram cat dureaza calculele
    auto startTimer = std::chrono::high_resolution_clock::now();


    //1. miscare
    for (auto& shape : shapes) {
        shape.velocity.y -= gravity * deltaTimeSeconds;
        shape.centerPosition += shape.velocity * deltaTimeSeconds;
        KeepInside(shape);
    }

    //2. coliziuni, in mai multe treceri: rezolvarea unei perechi poate crea alta suprapunere
    for (int it = 0; it < COLLISION_ITERATIONS; it++) {
        BuildPairs();                                   // O(n)
        for (const auto& p : pairs) ResolveCollision(shapes[p.first], shapes[p.second]);
        for (auto& s : shapes) KeepInside(s);
    }

    // stop timer
    auto endTimer = std::chrono::high_resolution_clock::now();
    auto timerDurationMs = std::chrono::duration<float, std::milli>(endTimer - startTimer).count();

    // Time measurements for framerate calculation
    // Measure speed
    double currentTime = glfwGetTime();
    nbFrames++;
    if (currentTime - lastTime >= 1.0) { // If last prinf() was more than 1 sec ago
        // printf and reset timer
        double fps = double(nbFrames) / (currentTime - lastTime);

        printf("%.2f FPS | %.2f ms\n", fps, timerDurationMs);
        nbFrames = 0;
        lastTime = currentTime;
    }

}


void GPGPU::FrameEnd()
{
    //DrawCoordinateSystem();
}

void GPGPU::RenderSimpleMesh(Mesh* mesh, Shader* shader, const glm::mat4& model, const glm::vec3& object_color)
{
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    // Render an object using the specified shader and the specified position
    glUseProgram(shader->program);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glm::vec3 eye_position = GetSceneCamera()->m_transform->GetWorldPosition();
    // TODO(student): Set eye position (camera position) uniform
    glUniform3fv(glGetUniformLocation(shader->program, "eye_position"), 1, glm::value_ptr(eye_position));

    glm::vec3 material_ka = object_color;
    glm::vec3 material_kd = object_color;
    glm::vec3 material_ks = object_color;
    int material_shininess = 30;
    // TODO(student): Set material property uniforms (shininess, ka, kd, ks)
    glUniform3fv(glGetUniformLocation(shader->program, "material_ka"), 1, glm::value_ptr(material_ka));
    glUniform3fv(glGetUniformLocation(shader->program, "material_kd"), 1, glm::value_ptr(material_kd));
    glUniform3fv(glGetUniformLocation(shader->program, "material_ks"), 1, glm::value_ptr(material_ks));
    glUniform1i(glGetUniformLocation(shader->program, "material_shininess"), material_shininess);

    // Send the model matrix uniform
    GLint loc_model_matrix = glGetUniformLocation(shader->program, "Model");
    glUniformMatrix4fv(loc_model_matrix, 1, GL_FALSE, glm::value_ptr(model));

    // Send the view matrix unfirom
    glm::mat4 view = GetSceneCamera()->GetViewMatrix();
    int loc_view_matrix = glGetUniformLocation(shader->program, "View");
    glUniformMatrix4fv(loc_view_matrix, 1, GL_FALSE, glm::value_ptr(view));

    // Send the projection matrix uniform
    glm::mat4 projection = GetSceneCamera()->GetProjectionMatrix();
    int loc_projection_matrix = glGetUniformLocation(shader->program, "Projection");
    glUniformMatrix4fv(loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projection));

    // Draw the object
    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0);
}

void GPGPU::CreateFramebuffer(int width, int height)
{
    // TODO(student): In this method, use the attributes
    // 'framebuffer_object', 'color_texture' and 'depth_texture'
    // declared in lab09.h

    // TODO(student): Generate and bind the framebuffer
    glGenFramebuffers(1, &framebuffer_object);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_object);

    // TODO(student): Generate, bind and initialize the color texture
    glGenTextures(1, &color_texture);
    glBindTexture(GL_TEXTURE_2D, color_texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    // TODO(student): Bind the color texture to the
    // framebuffer as a color attachment at position 0
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, color_texture, 0);

    // TODO(student): Generate, bind and initialize the depth texture
    glGenTextures(1, &depth_texture);
    glBindTexture(GL_TEXTURE_2D, depth_texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    // TODO(student): Bind the depth texture to the framebuffer as a depth attachment
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depth_texture, 0);

    // TODO(student): Set the color texture as the draw texture
    GLenum draw_buffers[1] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, draw_buffers);

    // TODO(student): Check the status of the framebuffer
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
    }

    // Bind the default framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


/*
 *  These are callback functions. To find more about callbacks and
 *  how they behave, see `input_controller.h`.
 */


void GPGPU::OnInputUpdate(float deltaTime, int mods)
{
    if (!window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        const float speed = 2;

        glm::vec3 up = glm::vec3(0, 1, 0);
        glm::vec3 right = GetSceneCamera()->m_transform->GetLocalOXVector();
        glm::vec3 forward = GetSceneCamera()->m_transform->GetLocalOZVector();
        forward = glm::normalize(glm::vec3(forward.x, 0, forward.z));

    }

}

void GPGPU::OnKeyPress(int key, int mods)
{
    // Add key press event
    // Spawn cube within big cube
    if (key == GLFW_KEY_1)
    {
        Shape newShape(ShapeType::Cube, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
		shapes.push_back(newShape);
		printf("Spawned cube at position (%.2f, %.2f, %.2f)\n", newShape.centerPosition.x, newShape.centerPosition.y, newShape.centerPosition.z); 
	}
    // Spawn sphere within big cube
    if (key == GLFW_KEY_2)
    {
        Shape newShape(ShapeType::Sphere, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
		shapes.push_back(newShape);
		printf("Spawned sphere at position (%.2f, %.2f, %.2f)\n", newShape.centerPosition.x, newShape.centerPosition.y, newShape.centerPosition.z); 
    }
	// Spawn cylinder within big cube
    if (key == GLFW_KEY_3)
    {
        Shape newShape(ShapeType::Cylinder, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
		shapes.push_back(newShape);
		printf("Spawned cylinder at position (%.2f, %.2f, %.2f)\n", newShape.centerPosition.x, newShape.centerPosition.y, newShape.centerPosition.z);
    }
	// Spawn 100 spheres, 250 cubes, 500 cylinders within big cube
    if (key == GLFW_KEY_4)
    {
        for (int i = 0; i < 100; ++i) {
            Shape newShape(ShapeType::Sphere, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
        for (int i = 0; i < 250; ++i) {
            Shape newShape(ShapeType::Cube, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
        for (int i = 0; i < 500; ++i) {
            Shape newShape(ShapeType::Cylinder, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
    }
	// Spawn 250 spheres, 500 cubes, 1000 cylinders within big cube
    if (key == GLFW_KEY_5)
    {
        for (int i = 0; i < 250; ++i) {
            Shape newShape(ShapeType::Sphere, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
        for (int i = 0; i < 500; ++i) {
            Shape newShape(ShapeType::Cube, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
        for (int i = 0; i < 1000; ++i) {
            Shape newShape(ShapeType::Cylinder, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
	}
	// Spawn 500 spheres, 1000 cubes, 2500 cylinders within big cube
    if (key == GLFW_KEY_6)
    {
        for (int i = 0; i < 500; ++i) {
            Shape newShape(ShapeType::Sphere, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10, rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
        for (int i = 0; i < 1000; ++i) {
            Shape newShape(ShapeType::Cube, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10 , rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
        for (int i = 0; i < 2500; ++i) {
            Shape newShape(ShapeType::Cylinder, glm::vec3(rand() % bigCubeLength - bigCubeLength / 2, bigCubeLength / 2 + i / 10 , rand() % bigCubeLength - bigCubeLength / 2), 1, glm::vec3(0, 0, 0), 1);
            shapes.push_back(newShape);
        }
	}
	// Clear all shapes
    if (key == GLFW_KEY_7)
    {
        shapes.clear();
        printf("Cleared all shapes\n");
	}
    if (key == GLFW_KEY_8)
    {
        for (auto& s : shapes)
        {
            float x = (rand() % 201 - 100) / 10; // [-10,10]
            float y = (rand() % 201) / 10; //  [0,20] (mereu in sus)
            float z = (rand() % 201 - 100) / 10; // [-10, 10]

            s.velocity += glm::vec3(x, y, z);
        }
        printf("Random impulse applied\n");
    }
}



void GPGPU::OnKeyRelease(int key, int mods)
{
    // Add key release event
}


void GPGPU::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    // Add mouse move event
}


void GPGPU::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button press event
}


void GPGPU::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button release event
}


void GPGPU::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


void GPGPU::OnWindowResize(int width, int height)
{
}
