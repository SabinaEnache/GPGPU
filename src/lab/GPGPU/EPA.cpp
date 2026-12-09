#include "EPA.h"

#include <algorithm>
#include <cmath>
#include <utility>

// eroare pt epa pe sfere 
#define EPS  0.01f
// toleranta pt calculele de epa
#define EPA_TOL 0.01f
// nr iteratii alogoritm
#define EPA_MAX_ITERATIONS 4


struct Face
{
    int a, b, c;       //indici in politop
    glm::vec3 normal;  //normala spre exterior
    float distance;    //distanta de la origine la fata
};

//adauga punctul p doar daca mareste dimensiunea simplexului (punct -> linie -> triunghi -> tetraedru)
bool AddIfIndependent(std::vector<glm::vec3>& polytope, glm::vec3 p)
{
    if (polytope.size() == 1 && glm::length(p - polytope[0]) < EPA_TOL) return false;

    if (polytope.size() == 2)
    {
        glm::vec3 AB = normalize(polytope[1] - polytope[0]);
        if (glm::length(glm::cross(AB, p - polytope[0])) < EPA_TOL) return false; //p e pe linie
    }

    if (polytope.size() == 3)
    {
        glm::vec3 n = normalize(glm::cross(polytope[1] - polytope[0], polytope[2] - polytope[0]));
        if (std::abs(glm::dot(n, p - polytope[0])) < EPA_TOL) return false; //p e in planul triunghiului
    }

    polytope.push_back(p);
    return true;
}

//GJK se poate opri cu doar 3 puncte (originea e PE triunghi), dar EPA are nevoie de un tetraedru cu volum
bool BuildTetrahedron(Shape shapeA, Shape shapeB, std::vector<glm::vec3>& polytope)
{
    std::vector<glm::vec3> initial = polytope;
    polytope.clear();
    for (glm::vec3 p : initial)
        if (polytope.empty()) polytope.push_back(p);
        else AddIfIndependent(polytope, p);

    std::vector<glm::vec3> directions = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };

    //daca avem un triunghi, normala lui e cea mai buna directie pentru al patrulea punct
    if (polytope.size() == 3)
    {
        glm::vec3 n = normalize(glm::cross(polytope[1] - polytope[0], polytope[2] - polytope[0]));
        directions.insert(directions.begin(), { n, -n });
    }

    for (glm::vec3 d : directions)
    {
        if (polytope.size() == 4) break;
        AddIfIndependent(polytope, MinkowskiDifference(shapeA, shapeB, d));
    }

    return polytope.size() == 4;
}

//construieste o fata cu normala orientata spre exteriorul politopului
bool MakeFace(const std::vector<glm::vec3>& polytope, int a, int b, int c, glm::vec3 interior, Face& face)
{
    glm::vec3 n = glm::cross(polytope[b] - polytope[a], polytope[c] - polytope[a]);
    float len = glm::length(n);
    if (len < 1e-10f) return false; //triunghi degenerat

    n /= len;
    //orientam dupa un punct din interior, nu dupa origine (originea poate fi chiar pe fata)
    if (glm::dot(n, polytope[a] - interior) < 0)
    {
        n = -n;
        std::swap(b, c);
    }

    face = { a, b, c, n, glm::dot(n, polytope[a]) }; //distanta de la origine la planul fetei
    return true;
}

//daca muchia exista deja in sens invers, e comuna la doua fete sterse, deci nu face parte din contur
void AddEdge(std::vector<std::pair<int, int>>& edges, int a, int b)
{
    for (size_t i = 0; i < edges.size(); i++)
    {
        if (edges[i].first == b && edges[i].second == a)
        {
            edges.erase(edges.begin() + i);
            return;
        }
    }
    edges.push_back({ a, b });
}

//extindem politopul pana gasim fata diferentei Minkowski cea mai apropiata de origine
//normal = directia de la A catre B, depth = cat de mult se suprapun
bool EPA(const Shape& shapeA, const Shape& shapeB, const std::vector<glm::vec3>& simplex,
    glm::vec3& normal, float& depth)
{
    //doua sfere se rezolva direct: exact si mult mai rapid decat prin extinderea politopului
    if (shapeA.type == ShapeType::Sphere && shapeB.type == ShapeType::Sphere)
    {
        glm::vec3 AB = shapeB.centerPosition - shapeA.centerPosition;
        float dist = glm::length(AB);
        normal = dist > EPS ? AB / dist : glm::vec3(1, 0, 0);
        depth = (shapeA.length + shapeB.length) / 2 - dist;
        return depth >= 0;
    }

    std::vector<glm::vec3> polytope = simplex; //copie a simplexului lasat de GJK
    if (!BuildTetrahedron(shapeA, shapeB, polytope)) return false;

    glm::vec3 interior = (polytope[0] + polytope[1] + polytope[2] + polytope[3]) / 4.0f;

    std::vector<Face> faces;
    int start[4][3] = { {0,1,2}, {0,2,3}, {0,3,1}, {1,3,2} };
    for (auto& f : start)
    {
        Face face;
        if (!MakeFace(polytope, f[0], f[1], f[2], interior, face)) return false;
        faces.push_back(face);
    }

    for (int i = 0; i < EPA_MAX_ITERATIONS; i++)
    {
        //fata cea mai apropiata de origine
        Face closest = faces[0];
        for (const Face& f : faces)
            if (f.distance < closest.distance) closest = f;

        normal = closest.normal;
        depth = std::max(closest.distance, 0.0f);

        //incercam sa impingem fata respectiva mai departe
        glm::vec3 supportPoint = MinkowskiDifference(shapeA, shapeB, closest.normal);
        if (glm::dot(supportPoint, closest.normal) - closest.distance < EPA_TOL)
            return true; //nu se mai poate extinde, am ajuns la margine

        polytope.push_back(supportPoint);
        int newIndex = (int)polytope.size() - 1;

        //stergem fetele vizibile din noul punct si retinem conturul gaurii
        std::vector<std::pair<int, int>> edges;
        for (size_t j = 0; j < faces.size(); )
        {
            Face f = faces[j];
            if (glm::dot(f.normal, supportPoint - polytope[f.a]) > 1e-6f)
            {
                AddEdge(edges, f.a, f.b);
                AddEdge(edges, f.b, f.c);
                AddEdge(edges, f.c, f.a);
                faces.erase(faces.begin() + j);
            }
            else j++;
        }

        //inchidem gaura cu fete noi
        for (auto& e : edges)
        {
            Face face;
            if (MakeFace(polytope, e.first, e.second, newIndex, interior, face))
                faces.push_back(face);
        }

        if (faces.empty()) return false;
    }

    return true; //limita de iteratii: normal si depth sunt cea mai buna aproximare
}