#include "GJK.h"

#include <cmath>
#include <utility>

// eroare pt gjk
#define EPS  0.01f
// nr iteratii alogoritm
#define GJK_MAX_ITERATIONS 10


//produsul vectorial (AxB)xC unde A,B si C sunt vectori
glm::vec3 TripleProduct(glm::vec3 A, glm::vec3 B, glm::vec3 C)
{
    return glm::cross(glm::cross(A, B), C);
}

bool LineCase(std::vector<glm::vec3>& simplex, glm::vec3& direction)
{
    //printf("line case\n");
    glm::vec3 A = simplex[0];
    glm::vec3 B = simplex[1];
    glm::vec3 AB = normalize(B - A);
    glm::vec3 AO = normalize(-A);

    //cautam un al treilea punct
    if (glm::dot(AB, AO) > 0)
    {
        direction = TripleProduct(AB, AO, AB); //normala pe AB catre origine
    }
    else //originea e in partea opusa fata de B, deci ne uitam pe directia AO
    {
        simplex = { A };
        direction = AO;
    }
    //sanse minuscule ca originea sa fie pe linie, deci nu le luam in considerare si returnam mereu fals
    return false;
}

bool TriangleCase(std::vector<glm::vec3>& simplex, glm::vec3& direction)
{
    //printf("triangle case\n");
    glm::vec3 A = simplex[0];
    glm::vec3 B = simplex[1];
    glm::vec3 C = simplex[2];

    glm::vec3 AB = normalize(B - A);
    glm::vec3 AC = normalize(C - A);
    glm::vec3 AO = normalize(-A);

    glm::vec3 ABC = normalize(glm::cross(AB, AC)); //produs vectorial intre AB si AC => triunghiul ABC

    glm::vec3 normalaPeAB = TripleProduct(AC, AB, AB);
    glm::vec3 normalaPeAC = TripleProduct(AB, AC, AC);


    //Rab - cautam un alt punct pentru un triunghi nou
    if (glm::dot(normalaPeAB, AO) > 0) //daca produsul scalar dintre normala pe AB si AO > 0 (merge in directia opusa lui C)
    {
        //originea este dincolo de AB, deci C nu e bun
        simplex = { A, B };
        direction = normalaPeAB;
        return false;
    }

    //Rac - cautam un alt punct pentru un triunghi nou
    if (glm::dot(normalaPeAC, AO) > 0) //daca produsul scalar dintre normala pe AC si AO > 0 (merge in directia opusa lui B)
    {
        //inseamna ca originea e dincolo de AC, deci B nu e bun
        simplex = { A, C };
        direction = normalaPeAC;
        return false;
    }

    //daca originea nu este nici in Rab, nici in Rac, se verifica tot triunghiul
    float side = glm::dot(ABC, AO);
    if (std::abs(side) < EPS) return true; //daca produsul vectorial dintre triunghiul ABC si AO e basically zero => originea e PE triunghi
    if (side > 0) { //originea e deasupra triunghiului => tetraedru
        direction = ABC;
    }
    else { //originea e sub triunghi => tetraedru
        direction = -ABC;
    }
    return false;

    ////glm::dot(glm::cross(ABC,AC), AO) > 0 == glm::dot(normalaPeAB, AO) > 0
    //if (glm::dot(normalaPeAB, AO) > 0) //originea e dincolo de AB, deci eliminam C
    //{
    //    if (glm::dot(AC, AO) > 0) 
    //    {
    //        simplex = {A, C};
    //        direction = normalaPeAC;
    //        //direction = TripleProduct(AC, AO, AC);
    //    }
    //    else 
    //    {
    //        simplex = { A,C };
    //        return LineCase(simplex, direction);
    //    }
    //}
    //else
    //{
    //    if (glm::dot(glm::cross(AB, ABC), AO) > 0) 
    //    {
    //        simplex = { A,B };
    //        return LineCase(simplex, direction);
    //    }
    //    else
    //    {
    //        if (glm::dot(ABC, AO) > 0) 
    //        {
    //            direction = ABC;
    //        }
    //        else 
    //        {
    //            simplex = { A, B, C };
    //            direction = -ABC;
    //        }
    //    }
    //}

    //return false;
}

bool TetrahedronCase(std::vector<glm::vec3>& simplex, glm::vec3& direction)
{
    //printf("tetrahedron case\n");
    glm::vec3 A = simplex[0];
    glm::vec3 B = simplex[1];
    glm::vec3 C = simplex[2];
    glm::vec3 D = simplex[3];

    glm::vec3 AB = normalize(B - A);
    glm::vec3 AC = normalize(C - A);
    glm::vec3 AD = normalize(D - A);
    glm::vec3 AO = normalize(-A);

    glm::vec3 ABC = normalize(glm::cross(AB, AC));
    glm::vec3 ACD = normalize(glm::cross(AC, AD));
    glm::vec3 ABD = normalize(glm::cross(AD, AB));

    if (glm::dot(ABC, AO) > 0) { //daca originea e deasupra ABC
        simplex = { A,B,C };
        return TriangleCase(simplex, direction);
    }
    if (glm::dot(ACD, AO) > 0) { //daca originea e deasupra ACD
        simplex = { A,C,D };
        return TriangleCase(simplex, direction);
    }
    if (glm::dot(ABD, AO) > 0) { //daca originea e deasupra ABD
        simplex = { A, D, B };
        return TriangleCase(simplex, direction);
    }

    //daca originea e sub toate cele 3 triunghiuri (+BCD care e fostul ABC de la care am ajuns aici), inseamna ca originea este IN tetraedru
    return true;
}

bool HandleSimplex(std::vector<glm::vec3>& simplex, glm::vec3& direction)
{
    switch (simplex.size()) {
    case 2: return LineCase(simplex, direction);
    case 3: return TriangleCase(simplex, direction);
    case 4: return TetrahedronCase(simplex, direction);
    }
    return false;
}

bool GJK(const Shape& shapeA, const Shape& shapeB, std::vector<glm::vec3>& simplex)
{
    simplex.clear();
    glm::vec3 direction;
    glm::vec3 supportPoint = MinkowskiDifference(shapeA, shapeB, glm::vec3(1, 0, 0));

    simplex.insert(simplex.begin(), supportPoint);
    direction = normalize(-supportPoint);

    for (int i = 0; i < GJK_MAX_ITERATIONS; i++) {
        supportPoint = MinkowskiDifference(shapeA, shapeB, direction);

        if (glm::dot(supportPoint, direction) < 0)
        {
            return false;
        }

        simplex.insert(simplex.begin(), supportPoint);

        if (HandleSimplex(simplex, direction))
        {
            //std::cout << "Numarul de iteratii: " << i << endl;
            return true;
        }
    }
    return false;

}