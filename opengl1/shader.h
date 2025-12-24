#ifndef SHADER_H
#define SHADER_H

#include <GL/glew.h>
#include <string>
#include "math_utils.h"

class Shader {
public:
    GLuint id;
    
    Shader() : id(0) {}
    
    bool compile(const char* vert, const char* frag);
    void use() { glUseProgram(id); }
    void cleanup() { if (id) glDeleteProgram(id); }
    
    void setInt(const std::string& n, int v) { glUniform1i(glGetUniformLocation(id, n.c_str()), v); }
    void setFloat(const std::string& n, float v) { glUniform1f(glGetUniformLocation(id, n.c_str()), v); }
    void setVec3(const std::string& n, const Vec3& v) { glUniform3f(glGetUniformLocation(id, n.c_str()), v.x, v.y, v.z); }
    void setMat4(const std::string& n, const Mat4& m) { glUniformMatrix4fv(glGetUniformLocation(id, n.c_str()), 1, GL_FALSE, m.data()); }
};

// Шейдеры
extern const char* vertexShaderSrc;
extern const char* fragmentShaderSrc;
extern const char* instancedVertexShaderSrc;
extern const char* targetFragmentShaderSrc;
extern  const char* groundShaderSrc;
#endif
