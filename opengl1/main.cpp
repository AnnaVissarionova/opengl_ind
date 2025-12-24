#define _USE_MATH_DEFINES
#include <GL/glew.h>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>
#include <SFML/Graphics.hpp>

#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>

#include "math_utils.h"
#include "obj_loader.h"
#include "shader.h"
#include "light.h"
#include "projectile.h"

const float FIELD_SIZE = 100.0f;
const float ROAD_WIDTH = 10.0f;

// ============ SLEIGH (PLAYER) ============
struct Sleigh {
    Vec3 position;
    float yaw, pitch;
    float speed;
    
    Sleigh() : yaw(0), pitch(0), speed(30.0f) {}
    
    Vec3 getForward() const {
        return Vec3(std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch));
    }
    Vec3 getRight() const { return Vec3(std::cos(yaw), 0, -std::sin(yaw)); }
    
    Mat4 getMatrix() const {
        return Mat4::translate(position.x, position.y, position.z) * Mat4::rotateY(yaw) * Mat4::rotateX(pitch);
    }
    
    void update(float dt, bool fwd, bool back, bool left, bool right, bool up, bool down, bool pUp, bool pDown) {
        float mv = speed * dt, turn = 2.0f * dt, pt = 1.5f * dt;
        if (fwd) position = position + getForward() * mv;
        if (back) position = position - getForward() * mv;
        if (left) yaw += turn;
        if (right) yaw -= turn;
        if (up) position.y += mv;
        if (down) position.y -= mv;
        if (pUp) pitch += pt;
        if (pDown) pitch -= pt;
        
        pitch = std::max(-(float)M_PI/6, std::min((float)M_PI/6, pitch));
        position.y = std::max(5.0f, std::min(80.0f, position.y));
        position.x = std::max(-FIELD_SIZE, std::min(FIELD_SIZE, position.x));
        position.z = std::max(-FIELD_SIZE, std::min(FIELD_SIZE, position.z));
    }
};

// ============ RENDERER ============
class Renderer {
public:
    Shader mainShader, instancedShader, targetShader, groundShader;
    DirectionalLight sunLight;
    std::vector<PointLight> pointLights;
    
    bool init() {
        if (!mainShader.compile(vertexShaderSrc, fragmentShaderSrc)) return false;
        if (!instancedShader.compile(instancedVertexShaderSrc, fragmentShaderSrc)) return false;
        if (!targetShader.compile(instancedVertexShaderSrc, targetFragmentShaderSrc)) return false;
        if (!groundShader.compile(vertexShaderSrc, groundShaderSrc)) return false;
        return true;
    }
    
    void setLightUniforms(Shader& s) {
        s.setVec3("dirLightDir", sunLight.direction);
        s.setVec3("dirLightColor", sunLight.color);
        s.setFloat("dirLightIntensity", sunLight.intensity);
        s.setVec3("ambient", Vec3(0.3f, 0.35f, 0.4f));
        
        s.setInt("numPointLights", (int)pointLights.size());
        for (size_t i = 0; i < pointLights.size() && i < 32; i++) {
            std::string idx = std::to_string(i);
            s.setVec3("pointLightPos[" + idx + "]", pointLights[i].position);
            s.setVec3("pointLightColor[" + idx + "]", pointLights[i].color);
            s.setFloat("pointLightIntensity[" + idx + "]", pointLights[i].intensity);
            s.setFloat("pointLightRadius[" + idx + "]", pointLights[i].radius);
        }
    }
    
    void cleanup() {
        mainShader.cleanup();
        instancedShader.cleanup();
        targetShader.cleanup();
    }
};




struct CrossRoadsGround {
    GLuint VAO, VBO, roadTexture, grassTexture;
    int vertexCount;

    CrossRoadsGround() : VAO(0), VBO(0), roadTexture(0), grassTexture(0), vertexCount(0) {}

    bool isOnRoad(float x, float z) {
        float halfWidth = ROAD_WIDTH / 2.0f;
        if (std::abs(x) < halfWidth) return true;  // Дорога по оси Z
        if (std::abs(z) < halfWidth) return true;  // Дорога по оси X
        return false;
    }

    void create(float size, int subdivs) {
        std::vector<float> verts;
        float step = size / subdivs, half = size / 2;

        for (int i = 0; i < subdivs; i++) {
            for (int j = 0; j < subdivs; j++) {
                float x0 = -half + i * step, z0 = -half + j * step;
                float x1 = x0 + step, z1 = z0 + step;
                float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
                float roadHalfWidth = ROAD_WIDTH / 2.0f;
                bool onRoad = isOnRoad(cx, cz);

                // UV для текстуры (разный масштаб тайлинга для дороги и травы)
                float u0, v0, u1, v1;
                if (onRoad) {
                    u0 = x0 * 0.05f; v0 = z0 * 0.05f;
                    u1 = x1 * 0.05f; v1 = z1 * 0.05f;
                }
                else {
                    // Трава - более мелкий тайлинг
                    u0 = x0 * 0.05f; v0 = z0 * 0.05f;
                    u1 = x1 * 0.05f; v1 = z1 * 0.05f;
                }

                // Помечаем тип поверхности в нормали Y (1.0 = трава, 0.0 = дорога)
                float surfaceType = onRoad ? 0.0f : 1.0f;
                float nx = surfaceType;  
                float ny = 1.0f;         
                float nz = 0.0f;       

                float t1[] = { x0,0,z0, nx,ny,nz, u0,v0,  x1,0,z0, nx,ny,nz, u1,v0,  x1,0,z1, nx,ny,nz, u1,v1 };
                float t2[] = { x0,0,z0, nx,ny,nz, u0,v0,  x1,0,z1, nx,ny,nz, u1,v1,  x0,0,z1, nx,ny,nz, u0,v1 };
                for (int k = 0; k < 24; k++) verts.push_back(t1[k]);
                for (int k = 0; k < 24; k++) verts.push_back(t2[k]);
            }
        }
        vertexCount = (int)verts.size() / 8;

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);

        // Загружаем текстуры из файлов
        roadTexture = loadTexture("resources/road4.jpg", true);
        grassTexture = loadTexture("resources/grass.jpg");

        std::cout << "CrossRoadsGround created:" << std::endl;
        std::cout << "  - roadTexture ID: " << roadTexture << std::endl;
        std::cout << "  - grassTexture ID: " << grassTexture << std::endl;
        std::cout << "  - vertexCount: " << vertexCount << std::endl;
    }

    void draw(Shader& s, const Mat4& view, const Mat4& proj, const Vec3& cam,
        const DirectionalLight& sunLight, const std::vector<PointLight>& pointLights) {
        s.use();
        s.setMat4("model", Mat4());
        s.setMat4("view", view);
        s.setMat4("projection", proj);
        s.setVec3("viewPos", cam);
        s.setVec3("objectColor", Vec3(0.5f, 0.5f, 0.5f)); // запасной цвет

        // Настройка освещения (пример)
        s.setVec3("dirLightDir", Vec3(-0.2f, -1.0f, -0.3f));
        s.setVec3("dirLightColor", Vec3(1.0f, 1.0f, 1.0f));
        s.setFloat("dirLightIntensity", 0.8f);
        s.setVec3("ambient", Vec3(0.2f, 0.2f, 0.2f));

        s.setInt("numPointLights", (int)pointLights.size());
        for (size_t i = 0; i < pointLights.size() && i < 8; i++) {
            std::string idx = std::to_string(i);
            s.setVec3("pointLightPos[" + idx + "]", pointLights[i].position);
            s.setVec3("pointLightColor[" + idx + "]", pointLights[i].color);
            s.setFloat("pointLightIntensity[" + idx + "]", pointLights[i].intensity);
            s.setFloat("pointLightRadius[" + idx + "]", pointLights[i].radius);
        }

        // Передаем обе текстуры в разные текстурные юниты
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grassTexture);
        s.setInt("grassTex", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, roadTexture);
        s.setInt("roadTex", 1);

        // Рисуем одним проходом
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);

        // Отключаем текстуры
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void cleanup() {
                if (VAO) glDeleteVertexArrays(1, &VAO);
                if (VBO) glDeleteBuffers(1, &VBO);
                if (roadTexture) {
                    glDeleteTextures(1, &roadTexture);
                    std::cout << "Deleted road texture: " << roadTexture << std::endl;
                }
                if (grassTexture) {
                    glDeleteTextures(1, &grassTexture);
                    std::cout << "Deleted grass texture: " << grassTexture << std::endl;
                }
                VAO = VBO = roadTexture = grassTexture = 0;
                vertexCount = 0;
            }
};
// ============ BLIZZARD WALLS (simple rotating cylinder) ============
struct BlizzardWalls {
    GLuint VAO, VBO, texture;
    int vertexCount;
    
    BlizzardWalls() : VAO(0), VBO(0), texture(0), vertexCount(0) {}
    
    void create(float radius, float height) {
        std::vector<float> verts;
        int segments = 64;
        
        for (int i = 0; i < segments; i++) {
            float a1 = 2.0f * (float)M_PI * i / segments;
            float a2 = 2.0f * (float)M_PI * (i + 1) / segments;
            
            float x1 = radius * std::cos(a1), z1 = radius * std::sin(a1);
            float x2 = radius * std::cos(a2), z2 = radius * std::sin(a2);
            
            float nx1 = -std::cos(a1), nz1 = -std::sin(a1);
            float nx2 = -std::cos(a2), nz2 = -std::sin(a2);
            
            float u1 = (float)i / segments * 8.0f;
            float u2 = (float)(i + 1) / segments * 8.0f;
            
            float t1[] = {
                x1, 0, z1, nx1, 0, nz1, u1, 0,
                x2, 0, z2, nx2, 0, nz2, u2, 0,
                x2, height, z2, nx2, 0, nz2, u2, 1
            };
            float t2[] = {
                x1, 0, z1, nx1, 0, nz1, u1, 0,
                x2, height, z2, nx2, 0, nz2, u2, 1,
                x1, height, z1, nx1, 0, nz1, u1, 1
            };
            
            for (int k = 0; k < 24; k++) verts.push_back(t1[k]);
            for (int k = 0; k < 24; k++) verts.push_back(t2[k]);
        }
        
        vertexCount = (int)verts.size() / 8;
        
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);
        
        texture = createBlizzardTexture();
    }
    
    GLuint createBlizzardTexture() {
        const int size = 256;
        std::vector<unsigned char> data(size * size * 4);
        std::srand(789);
        
        for (int y = 0; y < size; y++) {
            for (int x = 0; x < size; x++) {
                int idx = (y * size + x) * 4;
                
                // Gradient from bottom to top
                float gradient = (float)y / size;
                
                // Wave pattern for snow/fog particles
                float noise = (float)(std::rand() % 100) / 100.0f;
                float wave = std::sin(x * 0.3f + noise * 10) * std::cos(y * 0.2f + noise * 10);
                float particle = wave * 0.5f + 0.5f;
                
                int base = (int)(180 + gradient * 60 + particle * 15);
                base = std::max(150, std::min(255, base));
                
                // White/light blue tones only
                data[idx] = base;
                data[idx+1] = base + 5;
                data[idx+2] = base + 10;
                data[idx+3] = (int)(120 + gradient * 130); 
            }
        }
        
        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        return tex;
    }
    
    void draw(Shader& s, const Mat4& view, const Mat4& proj, const Vec3& cam, float time) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        
        s.use();
        Mat4 model = Mat4::rotateY(time * 0.1f);
        s.setMat4("model", model);
        s.setMat4("view", view);
        s.setMat4("projection", proj);
        s.setVec3("viewPos", cam);
        s.setInt("useTexture", 1);
        s.setVec3("objectColor", Vec3(0.95f, 0.97f, 1.0f));
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        s.setInt("tex", 0);
        
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);
        
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    
    void cleanup() {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (texture) glDeleteTextures(1, &texture);
    }
};

// ============ CIRCULAR TARGET (billboard facing player) ============
struct CircularTarget {
    GLuint VAO, VBO, instanceVBO;
    int vertexCount;
    std::vector<Vec3> positions;
    std::vector<bool> active;
    
    CircularTarget() : VAO(0), VBO(0), instanceVBO(0), vertexCount(0) {}
    
    void create(float radius, int segments) {
        std::vector<float> verts;
        
        // Круглый диск из треугольников
        for (int i = 0; i < segments; i++) {
            float a1 = 2.0f * (float)M_PI * i / segments;
            float a2 = 2.0f * (float)M_PI * (i + 1) / segments;
            
            float x1 = radius * std::cos(a1), y1 = radius * std::sin(a1);
            float x2 = radius * std::cos(a2), y2 = radius * std::sin(a2);
            
            float u1 = 0.5f + 0.5f * std::cos(a1), v1 = 0.5f + 0.5f * std::sin(a1);
            float u2 = 0.5f + 0.5f * std::cos(a2), v2 = 0.5f + 0.5f * std::sin(a2);
            
            // Треугольник: центр -> точка1 -> точка2
            float tri[] = {
                0, 0, 0,     0, 0, 1,   0.5f, 0.5f,
                x1, y1, 0,   0, 0, 1,   u1, v1,
                x2, y2, 0,   0, 0, 1,   u2, v2
            };
            for (int k = 0; k < 24; k++) verts.push_back(tri[k]);
        }
        
        vertexCount = (int)verts.size() / 8;
        
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &instanceVBO);
        
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3*sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6*sizeof(float)));
        
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        for (int i = 0; i < 4; i++) {
            glEnableVertexAttribArray(3 + i);
            glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(Mat4), (void*)(i * 16));
            glVertexAttribDivisor(3 + i, 1);
        }
        glBindVertexArray(0);
    }
    
    void updateTransforms(const Vec3& playerPos) {
        std::vector<Mat4> transforms;
        for (size_t i = 0; i < positions.size(); i++) {
            if (!active[i]) continue;
            
            Vec3 pos = positions[i];
            // Направление на игрока
            Vec3 toPlayer = playerPos - pos;
            float angleY = std::atan2(toPlayer.x, toPlayer.z);
            
            // Мишень стоит вертикально и смотрит на игрока
            Mat4 t = Mat4::translate(pos.x, pos.y, pos.z) * Mat4::rotateY(angleY);
            transforms.push_back(t);
        }
        
        if (!transforms.empty()) {
            glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
            glBufferData(GL_ARRAY_BUFFER, transforms.size() * sizeof(Mat4), transforms.data(), GL_DYNAMIC_DRAW);
        }
    }
    
    int getActiveCount() {
        int count = 0;
        for (bool a : active) if (a) count++;
        return count;
    }
    
    std::vector<Vec3> getActivePositions() {
        std::vector<Vec3> result;
        for (size_t i = 0; i < positions.size(); i++) {
            if (active[i]) result.push_back(positions[i]);
        }
        return result;
    }
    
    void removeTarget(int activeIndex) {
        int count = 0;
        for (size_t i = 0; i < positions.size(); i++) {
            if (active[i]) {
                if (count == activeIndex) {
                    active[i] = false;
                    std::cout << "Target destroyed!" << std::endl;
                    return;
                }
                count++;
            }
        }
    }
    
    void draw() {
        int count = getActiveCount();
        if (count == 0) return;
        
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        glBindVertexArray(VAO);
        glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount, count);
        glBindVertexArray(0);
        
        glDisable(GL_BLEND);
    }
    
    void cleanup() {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (instanceVBO) glDeleteBuffers(1, &instanceVBO);
    }
};

// ============ MAIN ============
int main() {
    std::srand((unsigned)std::time(nullptr));
    
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.stencilBits = 8;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;
    
    sf::RenderWindow window(sf::VideoMode({1280, 720}), "Sleigh Gift Delivery", sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    window.setActive(true);
    
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::cerr << "GLEW failed" << std::endl; return -1; }
    
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glClearColor(0.75f, 0.82f, 0.88f, 1.0f);
    
    Renderer renderer;
    if (!renderer.init()) return -1;
    
    std::cout << "\n=== Loading models ===" << std::endl;
    
    // Models
    Model sleighModel, treeModel, lampModel, giftModel;
    sleighModel.load("resources/sleigh.obj", "resources/sleigh.png", 7.0f);
    sleighModel.setupBuffers();
    
    treeModel.load("resources/tree.obj", "resources/tree.png", 30.0f);
    treeModel.setupBuffers();
    
    lampModel.load("resources/lamp.obj", "resources/lamp.jpg", 9.0f);
    lampModel.setupBuffers();
    
    giftModel.load("resources/bag.obj", "resources/bag.png", 5.5f);
    giftModel.setupBuffers();
    
    // Instanced models
    InstancedModel houseInstanced;
    houseInstanced.load("resources/house.obj", "resources/house.png", 18.0f);
    
    InstancedModel flagInstanced;
    flagInstanced.load("resources/flag.obj", "resources/flag.png", 12.0f);
    
    InstancedModel gingerbreadInstanced;
    gingerbreadInstanced.load("resources/gingerbread.obj", "resources/gingerbread.png", 10.0f);
    
    // Ground
    CrossRoadsGround ground;
    ground.create(250.0f, 100);
    
    // Player
    Sleigh sleigh;
    sleigh.position = Vec3(0, 25, -40);
    
    // Projectile system
    ProjectileSystem projectiles;
    projectiles.init(&giftModel, 100);
    
    // Targets
    CircularTarget targets;
    targets.create(3.5f, 32);
    
    // Blizzard
    BlizzardWalls blizzard;
    blizzard.create(FIELD_SIZE + 20.0f, 100.0f);
    
    // ============ SETUP SCENE ============
    
    // Houses along the 4 roads - first 5 are targets, rest are decorative
    std::vector<Mat4> houseTransforms;
    std::vector<Vec3> housePositions;
    
    float houseDist = 35.0f;
    float houseSideOffset = 18.0f;
    
    // === TARGET HOUSES (первые 5) ===
    // Дом на +X дороге
    housePositions.push_back(Vec3(houseDist, 0, houseSideOffset));
    houseTransforms.push_back(Mat4::translate(houseDist, 0, houseSideOffset) * Mat4::rotateY(-(float)M_PI/2));
    
    housePositions.push_back(Vec3(houseDist + 35, 0, -houseSideOffset));
    houseTransforms.push_back(Mat4::translate(houseDist + 35, 0, -houseSideOffset) * Mat4::rotateY((float)M_PI/2));
    
    // Дом на -X дороге
    housePositions.push_back(Vec3(-houseDist, 0, -houseSideOffset));
    houseTransforms.push_back(Mat4::translate(-houseDist, 0, -houseSideOffset) * Mat4::rotateY((float)M_PI/2));
    
    // Дом на +Z дороге
    housePositions.push_back(Vec3(-houseSideOffset, 0, houseDist));
    houseTransforms.push_back(Mat4::translate(-houseSideOffset, 0, houseDist) * Mat4::rotateY(0));
    
    // Дом на -Z дороге
    housePositions.push_back(Vec3(houseSideOffset, 0, -houseDist));
    houseTransforms.push_back(Mat4::translate(houseSideOffset, 0, -houseDist) * Mat4::rotateY((float)M_PI));
    
    // === DECORATIVE HOUSES (без мишеней) ===
    // Дополнительные дома на +X
    housePositions.push_back(Vec3(houseDist + 50, 0, houseSideOffset));
    houseTransforms.push_back(Mat4::translate(houseDist + 50, 0, houseSideOffset) * Mat4::rotateY(-(float)M_PI/2));
    
    // Дополнительные дома на -X
    housePositions.push_back(Vec3(-houseDist - 25, 0, houseSideOffset));
    houseTransforms.push_back(Mat4::translate(-houseDist - 25, 0, houseSideOffset) * Mat4::rotateY(-(float)M_PI/2));
    
    housePositions.push_back(Vec3(-houseDist - 50, 0, -houseSideOffset));
    houseTransforms.push_back(Mat4::translate(-houseDist - 50, 0, -houseSideOffset) * Mat4::rotateY((float)M_PI/2));
    
    // Дополнительные дома на +Z
    housePositions.push_back(Vec3(houseSideOffset, 0, houseDist + 25));
    houseTransforms.push_back(Mat4::translate(houseSideOffset, 0, houseDist + 25) * Mat4::rotateY((float)M_PI));
    
    housePositions.push_back(Vec3(-houseSideOffset, 0, houseDist + 50));
    houseTransforms.push_back(Mat4::translate(-houseSideOffset, 0, houseDist + 50) * Mat4::rotateY(0));
    
    // Дополнительные дома на -Z
    housePositions.push_back(Vec3(-houseSideOffset, 0, -houseDist - 25));
    houseTransforms.push_back(Mat4::translate(-houseSideOffset, 0, -houseDist - 25) * Mat4::rotateY(0));
    
    housePositions.push_back(Vec3(houseSideOffset, 0, -houseDist - 50));
    houseTransforms.push_back(Mat4::translate(houseSideOffset, 0, -houseDist - 50) * Mat4::rotateY((float)M_PI));
    
    houseInstanced.updateInstances(houseTransforms);
    
    // Targets above ONLY first 5 houses
    for (int i = 0; i < 5; i++) {
        targets.positions.push_back(Vec3(housePositions[i].x, 16.0f, housePositions[i].z));
        targets.active.push_back(true);
    }
    
    // Lamps along roads and near houses
    auto addLamp = [&](float x, float z) {
        PointLight light;
        light.setPosition(x, 9.0f, z);
        light.setColor(1.0f, 0.85f, 0.2f);
        light.setIntensity(8.0f);
        light.setRadius(50.0f);
        light.setModel(&lampModel, Vec3(0, -9.0f, 0), 1.0f);
        renderer.pointLights.push_back(light);
    };
    
    // Фонари вдоль 4 дорог 
    float lampOffset = ROAD_WIDTH / 2 + 3.0f;
    for (float dist = 20.0f; dist < FIELD_SIZE - 20; dist += 30.0f) {
        addLamp(dist, lampOffset);
        addLamp(-dist, -lampOffset);
        addLamp(lampOffset, dist);
        addLamp(-lampOffset, -dist);
    }
    
    // Фонари у домов
    for (auto& hp : housePositions) {
        Vec3 perp = (std::abs(hp.x) > std::abs(hp.z)) ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
        addLamp(hp.x + perp.x * 10, hp.z + perp.z * 10);
    }
    
    // Collect occupied positions
    std::vector<Vec3> occupied;
    for (auto& hp : housePositions) occupied.push_back(hp);
    for (auto& lp : renderer.pointLights) occupied.push_back(lp.position);
    
    auto isFree = [&](float x, float z) -> bool {
        if (ground.isOnRoad(x, z)) return false;
        if (std::sqrt(x*x + z*z) < 25.0f) return false;
        for (auto& op : occupied) {
            float d = std::sqrt((x-op.x)*(x-op.x) + (z-op.z)*(z-op.z));
            if (d < 10.0f) return false;
        }
        return true;
    };
    
    // Decorations - flags and gingerbread men
    std::vector<Mat4> flagTransforms;
    std::vector<Mat4> gingerbreadTransforms;
    
    // Place decorations away from roads, houses and lamps
    for (int i = 0; i < 30; i++) {
        float x, z;
        int att = 0;
        do {
            x = ((std::rand() % 1000) / 1000.0f - 0.5f) * FIELD_SIZE * 1.7f;
            z = ((std::rand() % 1000) / 1000.0f - 0.5f) * FIELD_SIZE * 1.7f;
            att++;
        } while (!isFree(x, z) && att < 30);
        
        if (att < 30) {
            float rot = (std::rand() % 360) * (float)M_PI / 180.0f;
            float scale = 0.8f + (std::rand() % 40) / 100.0f;
            
            if (i < 15) {
                // Flags - taller
                flagTransforms.push_back(Mat4::translate(x, 0, z) * Mat4::rotateY(rot) * Mat4::scale(scale, scale * 1.5f, scale));
            } else {
                // Gingerbread men
                gingerbreadTransforms.push_back(Mat4::translate(x, 0, z) * Mat4::rotateY(rot) * Mat4::scale(scale, scale, scale));
            }
            occupied.push_back(Vec3(x, 0, z));
        }
    }
    
    flagInstanced.updateInstances(flagTransforms);
    gingerbreadInstanced.updateInstances(gingerbreadTransforms);
    
    std::cout << "Placed " << flagTransforms.size() << " flags and " << gingerbreadTransforms.size() << " gingerbread men" << std::endl;
    
    // Sun
    renderer.sunLight.setDirection(-0.001f, -5.001f, -0.001f);
    renderer.sunLight.setColor(1.0f, 0.97f, 0.9f);
    renderer.sunLight.setIntensity(0.3f);
    
    // ============ GAME LOOP ============
    sf::Clock clock;
    float totalTime = 0;
    float shootCooldown = 0;
    int score = 0;
    
    std::cout << "\n========== CONTROLS ===========" << std::endl;
    std::cout << "W/S - Forward/Back" << std::endl;
    std::cout << "A/D - Turn" << std::endl;
    std::cout << "Space/Shift - Up/Down" << std::endl;
    std::cout << "Q/E - Pitch" << std::endl;
    std::cout << "F - Shoot gift" << std::endl;
    std::cout << "ESC - Exit" << std::endl;
    std::cout << "================================\n" << std::endl;
    
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) dt = 0.1f;
        totalTime += dt;
        if (shootCooldown > 0) shootCooldown -= dt;
        
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            else if (const auto* r = event->getIf<sf::Event::Resized>())
                glViewport(0, 0, r->size.x, r->size.y);
            else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                if (k->code == sf::Keyboard::Key::Escape) window.close();
            }
        }
        
        // Shooting - check every frame
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F) && shootCooldown <= 0) {
            Vec3 shootDir = sleigh.getForward();
            shootDir.y -= 0.3f;
            projectiles.shoot(sleigh.position + Vec3(0, -2, 0), shootDir.normalize(), 35.0f);
            shootCooldown = 0.2f;
            std::cout << "Shot fired!" << std::endl;
        }
        
        sleigh.update(dt,
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E),
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q));
        
        projectiles.update(dt);
        
        std::vector<Vec3> activeTargetPos = targets.getActivePositions();
        int hitTarget = projectiles.checkTargetCollision(activeTargetPos, 4.5f);
        if (hitTarget >= 0) {
            targets.removeTarget(hitTarget);
            score++;
            std::cout << "Score: " << score << "/" << targets.positions.size() << std::endl;
        }
        
        targets.updateTransforms(sleigh.position);
        
        Vec3 camPos = sleigh.position - sleigh.getForward() * 22.0f + Vec3(0, 12, 0);
        Vec3 camTarget = sleigh.position + Vec3(0, 2, 0);
        
        sf::Vector2u ws = window.getSize();
        Mat4 proj = Mat4::perspective(60.0f * (float)M_PI / 180.0f, (float)ws.x / ws.y, 0.5f, 500.0f);
        Mat4 view = Mat4::lookAt(camPos, camTarget, Vec3(0, 1, 0));
        
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        renderer.mainShader.use();
        renderer.setLightUniforms(renderer.mainShader);
        renderer.instancedShader.use();
        renderer.setLightUniforms(renderer.instancedShader);
        renderer.targetShader.use();
        renderer.setLightUniforms(renderer.targetShader);
        renderer.targetShader.setFloat("time", totalTime);
        renderer.groundShader.use();
        renderer.setLightUniforms(renderer.groundShader);
        
        // Draw ground
        ground.draw(renderer.groundShader, view, proj, camPos, renderer.sunLight, renderer.pointLights);
        
        // Draw tree
        renderer.mainShader.use();
        renderer.mainShader.setMat4("model", Mat4());
        renderer.mainShader.setMat4("view", view);
        renderer.mainShader.setMat4("projection", proj);
        renderer.mainShader.setVec3("viewPos", camPos);
        renderer.mainShader.setInt("useTexture", 1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, treeModel.texture);
        renderer.mainShader.setInt("tex", 0);
        treeModel.draw();
        
        // Draw houses
        renderer.instancedShader.use();
        renderer.instancedShader.setMat4("view", view);
        renderer.instancedShader.setMat4("projection", proj);
        renderer.instancedShader.setVec3("viewPos", camPos);
        renderer.instancedShader.setInt("useTexture", 1);
        glBindTexture(GL_TEXTURE_2D, houseInstanced.baseModel.texture);
        renderer.instancedShader.setInt("tex", 0);
        houseInstanced.draw();
        
        // Draw decorations
        glBindTexture(GL_TEXTURE_2D, flagInstanced.baseModel.texture);
        flagInstanced.draw();
        glBindTexture(GL_TEXTURE_2D, gingerbreadInstanced.baseModel.texture);
        gingerbreadInstanced.draw();
        
        // Draw targets
        renderer.targetShader.use();
        renderer.targetShader.setMat4("view", view);
        renderer.targetShader.setMat4("projection", proj);
        renderer.targetShader.setVec3("viewPos", camPos);
        targets.draw();
        


        // Draw lamps
        renderer.mainShader.use();
        for (auto& light : renderer.pointLights) {
            if (light.model) {
                renderer.mainShader.setMat4("model", light.getModelMatrix());
                renderer.mainShader.setMat4("view", view);
                renderer.mainShader.setMat4("projection", proj);
                renderer.mainShader.setInt("useTexture", 1);
                glBindTexture(GL_TEXTURE_2D, light.model->texture);
                light.model->draw();
            }
        }
        
        // Draw sleigh
        renderer.mainShader.setMat4("model", sleigh.getMatrix());
        glBindTexture(GL_TEXTURE_2D, sleighModel.texture);
        sleighModel.draw();
        
        // Draw projectiles
        projectiles.render(renderer.instancedShader, view, proj, camPos);
        
        // Draw blizzard
        blizzard.draw(renderer.mainShader, view, proj, camPos, totalTime);
        
        window.display();
    }
    
    // Cleanup
    sleighModel.cleanup();
    treeModel.cleanup();
    lampModel.cleanup();
    giftModel.cleanup();
    houseInstanced.cleanup();
    flagInstanced.cleanup();
    gingerbreadInstanced.cleanup();
    ground.cleanup();
    targets.cleanup();
    blizzard.cleanup();
    projectiles.cleanup();
    renderer.cleanup();
    
    return 0;
}
