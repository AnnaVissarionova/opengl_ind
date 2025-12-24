#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Vec2 {
    float x, y;
    Vec2() : x(0), y(0) {}
    Vec2(float x, float y) : x(x), y(y) {}
    Vec2 operator+(const Vec2& v) const { return Vec2(x + v.x, y + v.y); }
    Vec2 operator-(const Vec2& v) const { return Vec2(x - v.x, y - v.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
};

struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }
    Vec3 operator-() const { return Vec3(-x, -y, -z); }
    float dot(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 cross(const Vec3& v) const {
        return Vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    Vec3 normalize() const {
        float len = length();
        return len > 0.0001f ? *this / len : *this;
    }
};

struct Mat4 {
    float m[16];
    
    Mat4() {
        for (int i = 0; i < 16; i++) m[i] = 0;
        m[0] = m[5] = m[10] = m[15] = 1;
    }
    
    static Mat4 translate(float x, float y, float z) {
        Mat4 mat;
        mat.m[12] = x; mat.m[13] = y; mat.m[14] = z;
        return mat;
    }
    
    static Mat4 scale(float x, float y, float z) {
        Mat4 mat;
        mat.m[0] = x; mat.m[5] = y; mat.m[10] = z;
        return mat;
    }
    
    static Mat4 rotateX(float a) {
        Mat4 mat;
        float c = std::cos(a), s = std::sin(a);
        mat.m[5] = c; mat.m[6] = s; mat.m[9] = -s; mat.m[10] = c;
        return mat;
    }
    
    static Mat4 rotateY(float a) {
        Mat4 mat;
        float c = std::cos(a), s = std::sin(a);
        mat.m[0] = c; mat.m[2] = -s; mat.m[8] = s; mat.m[10] = c;
        return mat;
    }
    
    static Mat4 rotateZ(float a) {
        Mat4 mat;
        float c = std::cos(a), s = std::sin(a);
        mat.m[0] = c; mat.m[1] = s; mat.m[4] = -s; mat.m[5] = c;
        return mat;
    }
    
    static Mat4 perspective(float fov, float aspect, float nnear, float ffar) {
        Mat4 mat;
        float tf = std::tan(fov / 2.0f);
        for (int i = 0; i < 16; i++) mat.m[i] = 0;
        mat.m[0] = 1.0f / (aspect * tf);
        mat.m[5] = 1.0f / tf;
        mat.m[10] = -(ffar + nnear) / (ffar - nnear);
        mat.m[11] = -1.0f;
        mat.m[14] = -(2.0f * ffar * nnear) / (ffar - nnear);
        return mat;
    }
    
    static Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up) {
        Vec3 f = (center - eye).normalize();
        Vec3 s = f.cross(up).normalize();
        Vec3 u = s.cross(f);
        Mat4 mat;
        mat.m[0] = s.x; mat.m[4] = s.y; mat.m[8] = s.z;
        mat.m[1] = u.x; mat.m[5] = u.y; mat.m[9] = u.z;
        mat.m[2] = -f.x; mat.m[6] = -f.y; mat.m[10] = -f.z;
        mat.m[12] = -s.dot(eye);
        mat.m[13] = -u.dot(eye);
        mat.m[14] = f.dot(eye);
        return mat;
    }
    
    Mat4 operator*(const Mat4& o) const {
        Mat4 r;
        for (int i = 0; i < 16; i++) r.m[i] = 0;
        for (int c = 0; c < 4; c++)
            for (int row = 0; row < 4; row++)
                for (int k = 0; k < 4; k++)
                    r.m[c * 4 + row] += m[k * 4 + row] * o.m[c * 4 + k];
        return r;
    }
    
    const float* data() const { return m; }
};

#endif
