#ifndef GAME_OBJECTS_H
#define GAME_OBJECTS_H

#include "math_utils.h"
#include "mesh.h"
#include <GL/glew.h>

// ======================= GAME OBJECT =======================
struct GameObject {
    Vec3 position;
    Vec3 rotation;
    Vec3 scale;
    GLuint texture;
    bool useTexture;
    Vec3 color;
    bool isTarget;
    
    GameObject() : position(0, 0, 0), rotation(0, 0, 0), scale(1, 1, 1), 
                    texture(0), useTexture(false), 
                   color(1, 1, 1), isTarget(false) {}
    
    Mat4 getModelMatrix() const {
        Mat4 model = Mat4::translate(position.x, position.y, position.z);
        model = model * Mat4::rotateY(rotation.y);
        model = model * Mat4::rotateX(rotation.x);
        model = model * Mat4::rotateZ(rotation.z);
        model = model * Mat4::scale(scale.x, scale.y, scale.z);
        return model;
    }
};

// ======================= POINT LIGHT =======================
struct PointLight {
    Vec3 position;
    Vec3 color;
    float intensity;
    float radius;
    
    PointLight() : position(0, 0, 0), color(1, 1, 1), intensity(1.0f), radius(20.0f) {}
};

// ======================= AIRSHIP (PLAYER) =======================
struct Airship {
    Vec3 position;
    float yaw;    // Rotation around Y axis
    float pitch;  // Rotation around X axis
    float speed;
    
    Airship() : position(0, 10, 0), yaw(0), pitch(0), speed(15.0f) {}
    
    Vec3 getForward() const {
        return Vec3(
            std::sin(yaw) * std::cos(pitch),
            -std::sin(pitch),
            std::cos(yaw) * std::cos(pitch)
        );
    }
    
    Vec3 getRight() const {
        return Vec3(std::cos(yaw), 0, -std::sin(yaw));
    }
    
    Mat4 getModelMatrix() const {
        Mat4 model = Mat4::translate(position.x, position.y, position.z);
        model = model * Mat4::rotateY(yaw);
        model = model * Mat4::rotateX(pitch);
        return model;
    }
    
    void update(float deltaTime, bool forward, bool backward, bool left, bool right,
                bool up, bool down, bool pitchUp, bool pitchDown, float fieldSize);
};

#endif // GAME_OBJECTS_H
