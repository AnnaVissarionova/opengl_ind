#ifndef TEXTURE_H
#define TEXTURE_H

#include <GL/glew.h>
#include <string>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cstdlib>

// Load texture from file (PNG, JPG, etc)
GLuint loadTexture(const std::string& path);

// Create solid color texture
GLuint createSolidColorTexture(float r, float g, float b);

// Create procedural textures
GLuint createGrassTexture();
GLuint createCheckerTexture(int size = 64);

#endif // TEXTURE_H
