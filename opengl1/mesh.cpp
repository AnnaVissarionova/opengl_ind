#include "mesh.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <limits>

// ======================= MESH IMPLEMENTATION =======================
void Mesh::setup() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex3D), vertices.data(), GL_STATIC_DRAW);
    
    // Position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), (void*)0);
    
    // Normal attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), (void*)offsetof(Vertex3D, normal));
    
    // TexCoord attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), (void*)offsetof(Vertex3D, texCoord));
    
    glBindVertexArray(0);
    
    calculateBounds();
}

void Mesh::draw() {
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertices.size());
    glBindVertexArray(0);
}

void Mesh::cleanup() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    VAO = VBO = 0;
}

void Mesh::calculateBounds() {
    if (vertices.empty()) return;
    
    minBounds = Vec3(std::numeric_limits<float>::max(), 
                     std::numeric_limits<float>::max(), 
                     std::numeric_limits<float>::max());
    maxBounds = Vec3(std::numeric_limits<float>::lowest(), 
                     std::numeric_limits<float>::lowest(), 
                     std::numeric_limits<float>::lowest());
    
    for (const auto& v : vertices) {
        if (v.position.x < minBounds.x) minBounds.x = v.position.x;
        if (v.position.y < minBounds.y) minBounds.y = v.position.y;
        if (v.position.z < minBounds.z) minBounds.z = v.position.z;
        if (v.position.x > maxBounds.x) maxBounds.x = v.position.x;
        if (v.position.y > maxBounds.y) maxBounds.y = v.position.y;
        if (v.position.z > maxBounds.z) maxBounds.z = v.position.z;
    }
}

Vec3 Mesh::getCenter() const {
    return Vec3(
        (minBounds.x + maxBounds.x) / 2.0f,
        (minBounds.y + maxBounds.y) / 2.0f,
        (minBounds.z + maxBounds.z) / 2.0f
    );
}

Vec3 Mesh::getSize() const {
    return Vec3(
        maxBounds.x - minBounds.x,
        maxBounds.y - minBounds.y,
        maxBounds.z - minBounds.z
    );
}

// ======================= OBJ LOADER =======================
bool loadOBJ(const std::string& path, Mesh& mesh) {
    std::vector<Vec3> temp_positions;
    std::vector<Vec3> temp_normals;
    std::vector<Vec2> temp_texcoords;
    
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Cannot open OBJ file: " << path << std::endl;
        return false;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        // Remove carriage return if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;
        
        if (prefix == "v") {
            Vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            temp_positions.push_back(pos);
        }
        else if (prefix == "vt") {
            Vec2 tex;
            iss >> tex.x >> tex.y;
            temp_texcoords.push_back(tex);
        }
        else if (prefix == "vn") {
            Vec3 norm;
            iss >> norm.x >> norm.y >> norm.z;
            temp_normals.push_back(norm);
        }
        else if (prefix == "f") {
            std::vector<std::string> faceTokens;
            std::string token;
            while (iss >> token) {
                faceTokens.push_back(token);
            }
            
            // Triangulate faces (fan triangulation for polygons)
            for (size_t i = 1; i + 1 < faceTokens.size(); i++) {
                std::string verts[3] = { faceTokens[0], faceTokens[i], faceTokens[i + 1] };
                
                for (int j = 0; j < 3; j++) {
                    Vertex3D vertex;
                    std::string v = verts[j];
                    
                    int posIdx = 0, texIdx = 0, normIdx = 0;
                    
                    // Parse v/vt/vn or v//vn or v/vt or v format
                    size_t firstSlash = v.find('/');
                    if (firstSlash == std::string::npos) {
                        // Only position
                        posIdx = std::stoi(v);
                    } else {
                        posIdx = std::stoi(v.substr(0, firstSlash));
                        size_t secondSlash = v.find('/', firstSlash + 1);
                        if (secondSlash == std::string::npos) {
                            // v/vt format
                            if (firstSlash + 1 < v.size()) {
                                texIdx = std::stoi(v.substr(firstSlash + 1));
                            }
                        } else {
                            // v/vt/vn or v//vn format
                            if (secondSlash > firstSlash + 1) {
                                texIdx = std::stoi(v.substr(firstSlash + 1, secondSlash - firstSlash - 1));
                            }
                            if (secondSlash + 1 < v.size()) {
                                normIdx = std::stoi(v.substr(secondSlash + 1));
                            }
                        }
                    }
                    
                    // Handle negative indices
                    if (posIdx < 0) posIdx = (int)temp_positions.size() + posIdx + 1;
                    if (texIdx < 0) texIdx = (int)temp_texcoords.size() + texIdx + 1;
                    if (normIdx < 0) normIdx = (int)temp_normals.size() + normIdx + 1;
                    
                    if (posIdx > 0 && posIdx <= (int)temp_positions.size()) {
                        vertex.position = temp_positions[posIdx - 1];
                    }
                    if (texIdx > 0 && texIdx <= (int)temp_texcoords.size()) {
                        vertex.texCoord = temp_texcoords[texIdx - 1];
                    }
                    if (normIdx > 0 && normIdx <= (int)temp_normals.size()) {
                        vertex.normal = temp_normals[normIdx - 1];
                    }
                    
                    mesh.vertices.push_back(vertex);
                }
            }
        }
    }
    
    // Generate normals if not present
    if (temp_normals.empty() && !mesh.vertices.empty()) {
        for (size_t i = 0; i + 2 < mesh.vertices.size(); i += 3) {
            Vec3& p0 = mesh.vertices[i].position;
            Vec3& p1 = mesh.vertices[i + 1].position;
            Vec3& p2 = mesh.vertices[i + 2].position;
            Vec3 edge1 = p1 - p0;
            Vec3 edge2 = p2 - p0;
            Vec3 normal = edge1.cross(edge2).normalize();
            mesh.vertices[i].normal = normal;
            mesh.vertices[i + 1].normal = normal;
            mesh.vertices[i + 2].normal = normal;
        }
    }
    
    file.close();
    std::cout << "Loaded OBJ: " << path << " (" << mesh.vertices.size() << " vertices)" << std::endl;
    return true;
}

// ======================= PROCEDURAL MESH GENERATORS =======================
void createCube(Mesh& mesh, float size) {
    float s = size / 2.0f;
    
    Vec3 positions[] = {
        // Front face
        {-s, -s,  s}, { s, -s,  s}, { s,  s,  s}, {-s,  s,  s},
        // Back face
        { s, -s, -s}, {-s, -s, -s}, {-s,  s, -s}, { s,  s, -s},
        // Top face
        {-s,  s,  s}, { s,  s,  s}, { s,  s, -s}, {-s,  s, -s},
        // Bottom face
        {-s, -s, -s}, { s, -s, -s}, { s, -s,  s}, {-s, -s,  s},
        // Right face
        { s, -s,  s}, { s, -s, -s}, { s,  s, -s}, { s,  s,  s},
        // Left face
        {-s, -s, -s}, {-s, -s,  s}, {-s,  s,  s}, {-s,  s, -s}
    };
    
    Vec3 normals[] = {
        {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}, {1, 0, 0}, {-1, 0, 0}
    };
    
    Vec2 texcoords[] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
    int indices[] = { 0, 1, 2, 0, 2, 3 };
    
    for (int face = 0; face < 6; face++) {
        for (int i = 0; i < 6; i++) {
            Vertex3D v;
            v.position = positions[face * 4 + indices[i]];
            v.normal = normals[face];
            v.texCoord = texcoords[indices[i]];
            mesh.vertices.push_back(v);
        }
    }
}

void createPlane(Mesh& mesh, float size, int subdivisions) {
    float step = size / subdivisions;
    float halfSize = size / 2.0f;
    
    for (int i = 0; i < subdivisions; i++) {
        for (int j = 0; j < subdivisions; j++) {
            float x0 = -halfSize + i * step;
            float z0 = -halfSize + j * step;
            float x1 = x0 + step;
            float z1 = z0 + step;
            
            float u0 = (float)i / subdivisions;
            float v0 = (float)j / subdivisions;
            float u1 = (float)(i + 1) / subdivisions;
            float v1 = (float)(j + 1) / subdivisions;
            
            Vec3 normal(0, 1, 0);
            
            // Triangle 1
            mesh.vertices.push_back({{x0, 0, z0}, normal, {u0, v0}});
            mesh.vertices.push_back({{x1, 0, z0}, normal, {u1, v0}});
            mesh.vertices.push_back({{x1, 0, z1}, normal, {u1, v1}});
            
            // Triangle 2
            mesh.vertices.push_back({{x0, 0, z0}, normal, {u0, v0}});
            mesh.vertices.push_back({{x1, 0, z1}, normal, {u1, v1}});
            mesh.vertices.push_back({{x0, 0, z1}, normal, {u0, v1}});
        }
    }
}

void createCone(Mesh& mesh, float radius, float height, int segments) {
    Vec3 tip(0, height, 0);
    
    for (int i = 0; i < segments; i++) {
        float angle1 = 2.0f * (float)M_PI * i / segments;
        float angle2 = 2.0f * (float)M_PI * (i + 1) / segments;
        
        Vec3 p1(radius * std::cos(angle1), 0, radius * std::sin(angle1));
        Vec3 p2(radius * std::cos(angle2), 0, radius * std::sin(angle2));
        
        // Side face
        Vec3 edge1 = p1 - tip;
        Vec3 edge2 = p2 - tip;
        Vec3 normal = edge2.cross(edge1).normalize();
        
        mesh.vertices.push_back({tip, normal, {0.5f, 1}});
        mesh.vertices.push_back({p1, normal, {(float)i / segments, 0}});
        mesh.vertices.push_back({p2, normal, {(float)(i + 1) / segments, 0}});
        
        // Bottom face
        Vec3 center(0, 0, 0);
        Vec3 bottomNormal(0, -1, 0);
        mesh.vertices.push_back({center, bottomNormal, {0.5f, 0.5f}});
        mesh.vertices.push_back({p2, bottomNormal, {0.5f + 0.5f * std::cos(angle2), 0.5f + 0.5f * std::sin(angle2)}});
        mesh.vertices.push_back({p1, bottomNormal, {0.5f + 0.5f * std::cos(angle1), 0.5f + 0.5f * std::sin(angle1)}});
    }
}

void createCylinder(Mesh& mesh, float radius, float height, int segments) {
    float halfHeight = height / 2.0f;
    
    for (int i = 0; i < segments; i++) {
        float angle1 = 2.0f * (float)M_PI * i / segments;
        float angle2 = 2.0f * (float)M_PI * (i + 1) / segments;
        
        float x1 = radius * std::cos(angle1);
        float z1 = radius * std::sin(angle1);
        float x2 = radius * std::cos(angle2);
        float z2 = radius * std::sin(angle2);
        
        Vec3 n1(std::cos(angle1), 0, std::sin(angle1));
        Vec3 n2(std::cos(angle2), 0, std::sin(angle2));
        
        // Side faces
        mesh.vertices.push_back({{x1, -halfHeight, z1}, n1, {(float)i / segments, 0}});
        mesh.vertices.push_back({{x2, -halfHeight, z2}, n2, {(float)(i + 1) / segments, 0}});
        mesh.vertices.push_back({{x2, halfHeight, z2}, n2, {(float)(i + 1) / segments, 1}});
        
        mesh.vertices.push_back({{x1, -halfHeight, z1}, n1, {(float)i / segments, 0}});
        mesh.vertices.push_back({{x2, halfHeight, z2}, n2, {(float)(i + 1) / segments, 1}});
        mesh.vertices.push_back({{x1, halfHeight, z1}, n1, {(float)i / segments, 1}});
        
        // Top cap
        Vec3 topCenter(0, halfHeight, 0);
        Vec3 topNormal(0, 1, 0);
        mesh.vertices.push_back({topCenter, topNormal, {0.5f, 0.5f}});
        mesh.vertices.push_back({{x1, halfHeight, z1}, topNormal, {0.5f + 0.5f * std::cos(angle1), 0.5f + 0.5f * std::sin(angle1)}});
        mesh.vertices.push_back({{x2, halfHeight, z2}, topNormal, {0.5f + 0.5f * std::cos(angle2), 0.5f + 0.5f * std::sin(angle2)}});
        
        // Bottom cap
        Vec3 bottomCenter(0, -halfHeight, 0);
        Vec3 bottomNormal(0, -1, 0);
        mesh.vertices.push_back({bottomCenter, bottomNormal, {0.5f, 0.5f}});
        mesh.vertices.push_back({{x2, -halfHeight, z2}, bottomNormal, {0.5f + 0.5f * std::cos(angle2), 0.5f + 0.5f * std::sin(angle2)}});
        mesh.vertices.push_back({{x1, -halfHeight, z1}, bottomNormal, {0.5f + 0.5f * std::cos(angle1), 0.5f + 0.5f * std::sin(angle1)}});
    }
}

void createSphere(Mesh& mesh, float radius, int rings, int segments) {
    for (int i = 0; i < rings; i++) {
        float phi1 = (float)M_PI * i / rings;
        float phi2 = (float)M_PI * (i + 1) / rings;
        
        for (int j = 0; j < segments; j++) {
            float theta1 = 2.0f * (float)M_PI * j / segments;
            float theta2 = 2.0f * (float)M_PI * (j + 1) / segments;
            
            Vec3 p1(radius * std::sin(phi1) * std::cos(theta1), radius * std::cos(phi1), radius * std::sin(phi1) * std::sin(theta1));
            Vec3 p2(radius * std::sin(phi1) * std::cos(theta2), radius * std::cos(phi1), radius * std::sin(phi1) * std::sin(theta2));
            Vec3 p3(radius * std::sin(phi2) * std::cos(theta2), radius * std::cos(phi2), radius * std::sin(phi2) * std::sin(theta2));
            Vec3 p4(radius * std::sin(phi2) * std::cos(theta1), radius * std::cos(phi2), radius * std::sin(phi2) * std::sin(theta1));
            
            Vec3 n1 = p1.normalize();
            Vec3 n2 = p2.normalize();
            Vec3 n3 = p3.normalize();
            Vec3 n4 = p4.normalize();
            
            float u1 = (float)j / segments;
            float u2 = (float)(j + 1) / segments;
            float v1 = (float)i / rings;
            float v2 = (float)(i + 1) / rings;
            
            if (i > 0) {
                mesh.vertices.push_back({p1, n1, {u1, v1}});
                mesh.vertices.push_back({p2, n2, {u2, v1}});
                mesh.vertices.push_back({p3, n3, {u2, v2}});
            }
            
            if (i < rings - 1) {
                mesh.vertices.push_back({p1, n1, {u1, v1}});
                mesh.vertices.push_back({p3, n3, {u2, v2}});
                mesh.vertices.push_back({p4, n4, {u1, v2}});
            }
        }
    }
}

void createEllipsoid(Mesh& mesh, float rx, float ry, float rz, int rings, int segments) {
    for (int i = 0; i < rings; i++) {
        float phi1 = (float)M_PI * i / rings;
        float phi2 = (float)M_PI * (i + 1) / rings;
        
        for (int j = 0; j < segments; j++) {
            float theta1 = 2.0f * (float)M_PI * j / segments;
            float theta2 = 2.0f * (float)M_PI * (j + 1) / segments;
            
            Vec3 p1(rx * std::sin(phi1) * std::cos(theta1), ry * std::cos(phi1), rz * std::sin(phi1) * std::sin(theta1));
            Vec3 p2(rx * std::sin(phi1) * std::cos(theta2), ry * std::cos(phi1), rz * std::sin(phi1) * std::sin(theta2));
            Vec3 p3(rx * std::sin(phi2) * std::cos(theta2), ry * std::cos(phi2), rz * std::sin(phi2) * std::sin(theta2));
            Vec3 p4(rx * std::sin(phi2) * std::cos(theta1), ry * std::cos(phi2), rz * std::sin(phi2) * std::sin(theta1));
            
            Vec3 n1(p1.x / (rx * rx), p1.y / (ry * ry), p1.z / (rz * rz));
            n1 = n1.normalize();
            Vec3 n2(p2.x / (rx * rx), p2.y / (ry * ry), p2.z / (rz * rz));
            n2 = n2.normalize();
            Vec3 n3(p3.x / (rx * rx), p3.y / (ry * ry), p3.z / (rz * rz));
            n3 = n3.normalize();
            Vec3 n4(p4.x / (rx * rx), p4.y / (ry * ry), p4.z / (rz * rz));
            n4 = n4.normalize();
            
            float u1 = (float)j / segments;
            float u2 = (float)(j + 1) / segments;
            float v1 = (float)i / rings;
            float v2 = (float)(i + 1) / rings;
            
            if (i > 0) {
                mesh.vertices.push_back({p1, n1, {u1, v1}});
                mesh.vertices.push_back({p2, n2, {u2, v1}});
                mesh.vertices.push_back({p3, n3, {u2, v2}});
            }
            
            if (i < rings - 1) {
                mesh.vertices.push_back({p1, n1, {u1, v1}});
                mesh.vertices.push_back({p3, n3, {u2, v2}});
                mesh.vertices.push_back({p4, n4, {u1, v2}});
            }
        }
    }
}

void createDisc(Mesh& mesh, float radius, int segments) {
    Vec3 center(0, 0, 0);
    Vec3 normal(0, 1, 0);
    
    for (int i = 0; i < segments; i++) {
        float angle1 = 2.0f * (float)M_PI * i / segments;
        float angle2 = 2.0f * (float)M_PI * (i + 1) / segments;
        
        Vec3 p1(radius * std::cos(angle1), 0, radius * std::sin(angle1));
        Vec3 p2(radius * std::cos(angle2), 0, radius * std::sin(angle2));
        
        mesh.vertices.push_back({center, normal, {0.5f, 0.5f}});
        mesh.vertices.push_back({p1, normal, {0.5f + 0.5f * std::cos(angle1), 0.5f + 0.5f * std::sin(angle1)}});
        mesh.vertices.push_back({p2, normal, {0.5f + 0.5f * std::cos(angle2), 0.5f + 0.5f * std::sin(angle2)}});
    }
}
