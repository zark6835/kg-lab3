#pragma once
// Завантаження 2D-текстур і кубічної карти (cubemap) з PNG-файлів через stb_image
#include <glad/gl.h>
#include <string>
#include <vector>

GLuint loadTexture(const std::string& path, bool clampToEdge = false);
// faces: +X, -X, +Y, -Y, +Z, -Z
GLuint loadCubemap(const std::vector<std::string>& faces);
