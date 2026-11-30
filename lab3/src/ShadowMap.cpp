#include "ShadowMap.h"
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

void ShadowMap::init(int resolution) {
    size = resolution;
    glGenTextures(1, &depthCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, depthCubemap);
    for (int i = 0; i < 6; ++i)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT32F, size, size, 0,
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    // шарове прикріплення: геометричний шейдер обирає грань через gl_Layer
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthCubemap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Shadow framebuffer is not complete");
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

std::array<glm::mat4, 6> ShadowMap::faceMatrices(const glm::vec3& p) const {
    glm::mat4 proj = glm::perspective(glm::radians(90.0f), 1.0f, 0.5f, farPlane);
    return {
        proj * glm::lookAt(p, p + glm::vec3( 1, 0, 0), glm::vec3(0, -1, 0)),
        proj * glm::lookAt(p, p + glm::vec3(-1, 0, 0), glm::vec3(0, -1, 0)),
        proj * glm::lookAt(p, p + glm::vec3( 0, 1, 0), glm::vec3(0, 0, 1)),
        proj * glm::lookAt(p, p + glm::vec3( 0,-1, 0), glm::vec3(0, 0, -1)),
        proj * glm::lookAt(p, p + glm::vec3( 0, 0, 1), glm::vec3(0, -1, 0)),
        proj * glm::lookAt(p, p + glm::vec3( 0, 0,-1), glm::vec3(0, -1, 0)),
    };
}
