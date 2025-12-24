#include "projectile.h"
#include "shader.h"
#include <GL/glew.h>
#include <cstdlib>

void ProjectileSystem::init(Model* projectileModel, int maxProjectiles) {
    model = projectileModel;
    projectiles.resize(maxProjectiles);
    
    glGenBuffers(1, &instanceVBO);
    
    glBindVertexArray(model->VAO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    
    for (int i = 0; i < 4; i++) {
        glEnableVertexAttribArray(3 + i);
        glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(Mat4), (void*)(i * sizeof(float) * 4));
        glVertexAttribDivisor(3 + i, 1);
    }
    glBindVertexArray(0);
}
void ProjectileSystem::shoot(Vec3 position, Vec3 direction, float speed) {
    for (auto& p : projectiles) {
        if (!p.active) {
            p.position = position;
            p.velocity = direction * speed;
            p.lifetime = 0;
            p.scale = 0.5f + (std::rand() % 10) / 4.0f;
            p.active = true;
            return;
        }
    }
}

void ProjectileSystem::update(float dt) {
    activeTransforms.clear();
    
    for (auto& p : projectiles) {
        if (p.active) {
            p.velocity.y -= gravity * dt;
            p.position = p.position + p.velocity * dt;
            p.lifetime += dt;
            
            if (p.position.y < 0 || p.lifetime > maxLifetime) {
                p.active = false;
            } else {
                Mat4 t = Mat4::translate(p.position.x, p.position.y, p.position.z);
                t = t * Mat4::rotateY(p.lifetime * 3.0f);
                t = t * Mat4::rotateX(p.lifetime * 2.0f);
                t = t * Mat4::scale(p.scale, p.scale, p.scale);
                activeTransforms.push_back(t);
            }
        }
    }
    
    updateInstanceBuffer();
}

void ProjectileSystem::updateInstanceBuffer() {
    if (activeTransforms.empty()) return;
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, activeTransforms.size() * sizeof(Mat4), 
                 activeTransforms.data(), GL_DYNAMIC_DRAW);
}

int ProjectileSystem::checkTargetCollision(const std::vector<Vec3>& targetPositions, float targetRadius) {
    for (auto& p : projectiles) {
        if (!p.active) continue;
        
        for (size_t i = 0; i < targetPositions.size(); i++) {
            Vec3 diff = p.position - targetPositions[i];
            float dist = diff.length();
            if (dist < targetRadius + p.scale) {
                p.active = false;
                return (int)i;
            }
        }
    }
    return -1;
}

void ProjectileSystem::render(Shader& shader, const Mat4& view, const Mat4& proj, const Vec3& camPos) {
    if (activeTransforms.empty() || !model) return;
    
    shader.use();
    shader.setMat4("view", view);
    shader.setMat4("projection", proj);
    shader.setVec3("viewPos", camPos);
    shader.setInt("useTexture", 1);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, model->texture);
    shader.setInt("tex", 0);
    
    glBindVertexArray(model->VAO);
    glDrawArraysInstanced(GL_TRIANGLES, 0, (GLsizei)model->vertices.size(), (GLsizei)activeTransforms.size());
    glBindVertexArray(0);
}

void ProjectileSystem::cleanup() {
    if (instanceVBO) glDeleteBuffers(1, &instanceVBO);
}
