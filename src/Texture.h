#pragma once
#include <glad/gl.h>
#include <string>
#include <vector>

GLuint loadTexture(const std::string& path, bool clampToEdge = false);
GLuint loadCubemap(const std::vector<std::string>& faces);
