#ifndef PROJECTILE_H
#define PROJECTILE_H

#include <GL/glew.h>
#include "math_utils.h"
#include "obj_loader.h"
#include <vector>

class Shader;

struct Projectile {
    Vec3 position;
    Vec3 velocity;
    float lifetime;
    float scale; 
    bool active;
    
    Projectile() : lifetime(0), scale(1.0f), active(false) {}
};

class ProjectileSystem {
public:
    Model* model;
    std::vector<Projectile> projectiles;
    std::vector<Mat4> activeTransforms;
    GLuint instanceVBO;
    float gravity;
    float maxLifetime;
    
    ProjectileSystem() : model(nullptr), instanceVBO(0), gravity(15.0f), maxLifetime(5.0f) {}
    
    void init(Model* projectileModel, int maxProjectiles = 50);
    void shoot(Vec3 position, Vec3 direction, float speed = 20.0f);
    void update(float dt);
    void render(Shader& shader, const Mat4& view, const Mat4& proj, const Vec3& camPos);
    void cleanup();
    
    // Check collision with targets, returns index of hit target or -1
    int checkTargetCollision(const std::vector<Vec3>& targetPositions, float targetRadius);
    
private:
    void updateInstanceBuffer();
};

#endif
