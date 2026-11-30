#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <array>

class ShadowMap {
public:
    GLuint fbo = 0;
    GLuint depthCubemap = 0;
    int size = 1024;
    float farPlane = 90.0f;

    void init(int resolution);
    std::array<glm::mat4, 6> faceMatrices(const glm::vec3& lightPos) const;
};
