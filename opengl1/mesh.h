#ifndef MESH_H
#define MESH_H

#include <GL/glew.h>
#include <vector>
#include <string>
#include "math_utils.h"

// ======================= VERTEX STRUCTURE =======================
struct Vertex3D {
    Vec3 position;
    Vec3 normal;
    Vec2 texCoord;
};

// ======================= MESH CLASS =======================
class Mesh {
public:
    std::vector<Vertex3D> vertices;
    GLuint VAO, VBO;
    
    Mesh() : VAO(0), VBO(0) {}
    
    void setup();
    void draw();
    void cleanup();
    
    // Bounding box for scaling
    Vec3 minBounds, maxBounds;
    void calculateBounds();
    Vec3 getCenter() const;
    Vec3 getSize() const;
};

// ======================= OBJ LOADER =======================
bool loadOBJ(const std::string& path, Mesh& mesh);

// ======================= PROCEDURAL MESH GENERATORS =======================
void createCube(Mesh& mesh, float size = 1.0f);
void createPlane(Mesh& mesh, float size = 50.0f, int subdivisions = 10);
void createCone(Mesh& mesh, float radius = 1.0f, float height = 2.0f, int segments = 16);
void createCylinder(Mesh& mesh, float radius = 0.5f, float height = 1.0f, int segments = 16);
void createSphere(Mesh& mesh, float radius = 1.0f, int rings = 16, int segments = 16);
void createEllipsoid(Mesh& mesh, float rx = 1.0f, float ry = 0.5f, float rz = 0.5f, int rings = 16, int segments = 16);
void createDisc(Mesh& mesh, float radius = 1.0f, int segments = 32);

#endif // MESH_H
