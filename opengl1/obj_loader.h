#ifndef OBJ_LOADER_H
#define OBJ_LOADER_H

#include <GL/glew.h>
#include <vector>
#include <string>
#include "math_utils.h"

struct Vertex {
    Vec3 position;
    Vec3 normal;
    Vec2 texCoord;
};

struct Model {
    std::vector<Vertex> vertices;
    GLuint VAO;
    GLuint VBO;
    GLuint texture;
    Vec3 minBound, maxBound;
    
    Model() : VAO(0), VBO(0), texture(0) {}
    
    void load(const std::string& objPath, const std::string& texPath, float targetSize);
    void setupBuffers();
    void draw();
    void cleanup();
    Vec3 getSize() const { return maxBound - minBound; }
    Vec3 getCenter() const { return (minBound + maxBound) * 0.5f; }
};

// Instanced rendering model
struct InstancedModel {
    Model baseModel;
    GLuint instanceVBO;
    std::vector<Mat4> transforms;
    
    InstancedModel() : instanceVBO(0) {}
    
    void load(const std::string& objPath, const std::string& texPath, float targetSize);
    void updateInstances(const std::vector<Mat4>& newTransforms);
    void draw();
    void cleanup();
};

GLuint loadTexture(const std::string& path, bool flipVertical = false);
GLuint createGrassSnowTexture();

#endif
