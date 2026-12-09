#pragma once

#include <string>
#include <unordered_map>
#include <random>
#include "components/simple_scene.h"
#include "components/transform.h"
#include "lab/lab04/transform3D.h"
#include "lab/GPGPU/Shape.h"

namespace lab
{
    class GPGPU : public gfxc::SimpleScene
    {
    public:
        GPGPU();
        ~GPGPU();

        void Init() override;

    private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void RenderSimpleMesh(Mesh* mesh, Shader* shader, const glm::mat4& model, const glm::vec3& object_color);
        Texture2D* LoadTexture(const char* imagePath);
        Texture2D* CreateTexture(unsigned int width, unsigned int height, unsigned int channels, unsigned char* data);
        void CreateFramebuffer(int width, int height);

        void ShowFramerate();

        void DrawQuad();
        void DrawSphere();
        void DrawCube();
        void DrawCylinder();
        void UpdateShapes();

        //gjk
        glm::vec3 TripleProduct(glm::vec3 A, glm::vec3 B, glm::vec3 C);
        glm::vec3 SupportShape(Shape shape, glm::vec3 direction);
        glm::vec3 MinkowskiDifference(Shape a, Shape b, glm::vec3 direction);
        bool AddIfIndependent(std::vector<glm::vec3>& polytope, glm::vec3 p);
        bool BuildTetrahedron(Shape shapeA, Shape shapeB, std::vector<glm::vec3>& polytope);

        void AddEdge(std::vector<std::pair<int, int>>& edges, int a, int b);
        bool EPA(Shape shapeA, Shape shapeB, glm::vec3& normal, float& depth);
        bool LineCase(std::vector<glm::vec3>& simplex, glm::vec3& direction);
        bool TriangleCase(std::vector<glm::vec3>& simplex, glm::vec3& direction);
        bool TetrahedronCase(std::vector<glm::vec3>& simplex, glm::vec3& direction);
        bool HandleSimplex(std::vector<glm::vec3>& simplex, glm::vec3& direction);
        bool GJK(Shape shapeA, Shape shapeB);

        void BuildPairs();
        void KeepInside(Shape& shape);
        void ResolveCollision(Shape& a, Shape& b);

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        Mesh* CreateMesh(const char* name, const std::vector<VertexFormat>& vertices, const std::vector<unsigned int>& indices);
		void SpawnShape(Shape shape);

        unsigned int framebuffer_object;
        unsigned int color_texture;
        unsigned int depth_texture;

        std::vector<Shape> shapes;
		int bigCubeLength;

        int gravity;

        double lastTime;
        int nbFrames;

        Shape newShape1;
        
        Shape newShape2;

        const float EPA_TOL = 0.1f;
        const int EPA_MAX_ITERATIONS = 8;
        const float FRICTION = 0.4f;

        const int COLLISION_ITERATIONS = 4;
        float restitution = 0.3f;

        std::vector<glm::vec3> simplex;
        glm::vec3 direction;

        struct Face {
            int a, b, c;       //indici in politop
            glm::vec3 normal;  //normala spre exterior
            float distance;    //distanta de la origine la fata
        };

        bool MakeFace(const std::vector<glm::vec3>& polytope, int a, int b, int c, glm::vec3 interior, Face& face);
        std::vector<std::pair<int, int>> pairs; std::vector<int> cellOf, cellStart, cellItems;

    };
}   // namespace lab
