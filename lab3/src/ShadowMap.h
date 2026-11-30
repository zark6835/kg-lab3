#pragma once
// Всеспрямована карта тіней для точкового джерела світла (кубічна текстура глибини)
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
    // 6 матриць "проєкція * вигляд" - по одній на кожну грань куба
    std::array<glm::mat4, 6> faceMatrices(const glm::vec3& lightPos) const;
};
