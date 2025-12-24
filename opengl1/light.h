#ifndef LIGHT_H
#define LIGHT_H

#include "math_utils.h"
#include "obj_loader.h"
#include <string>

// Точечный источник света с моделью
class PointLight {
public:
    Vec3 position;
    Vec3 color;
    float intensity;
    float radius;
    
    Model* model;           // Модель фонаря (nullptr если не нужна)
    Vec3 modelOffset;       // Смещение модели относительно позиции света
    float modelScale;
    float modelRotationY;
    
    PointLight() : position(0,0,0), color(1,1,1), intensity(1.0f), radius(20.0f),
                   model(nullptr), modelOffset(0,0,0), modelScale(1.0f), modelRotationY(0) {}
    
    void setPosition(float x, float y, float z) { position = Vec3(x, y, z); }
    void setColor(float r, float g, float b) { color = Vec3(r, g, b); }
    void setIntensity(float i) { intensity = i; }
    void setRadius(float r) { radius = r; }
    void setModel(Model* m, Vec3 offset = Vec3(0,0,0), float scale = 1.0f) {
        model = m;
        modelOffset = offset;
        modelScale = scale;
    }
    
    Mat4 getModelMatrix() const {
        Vec3 modelPos = position + modelOffset;
        return Mat4::translate(modelPos.x, modelPos.y, modelPos.z) 
             * Mat4::rotateY(modelRotationY)
             * Mat4::scale(modelScale, modelScale, modelScale);
    }
};

// Направленный источник света (солнце) - без модели
class DirectionalLight {
public:
    Vec3 direction;
    Vec3 color;
    float intensity;
    
    DirectionalLight() : direction(-0.01f, -0.01f, -0.01f), color(1,0.95f,0.9f), intensity(0.8f) {
        direction = direction.normalize();
    }
    
    void setDirection(float x, float y, float z) { direction = Vec3(x, y, z).normalize(); }
    void setColor(float r, float g, float b) { color = Vec3(r, g, b); }
    void setIntensity(float i) { intensity = i; }
};

#endif
