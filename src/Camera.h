#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    glm::vec3 position{0.0f, 15.0f, 42.0f};
    float yaw = -90.0f;
    float pitch = -20.0f;
    float fov = 50.0f;
    float speed = 12.0f;
    float sensitivity = 0.12f;

    bool orbitMode = false;
    glm::vec3 orbitTarget{0.0f};
    float orbitDistance = 8.0f;

    glm::vec3 front() const;
    glm::vec3 right() const;
    glm::vec3 up() const;

    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;

    enum Move { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };
    void move(Move dir, float dt, bool fast);
    void rotate(float dx, float dy);
    void zoom(float scroll);
    void updateOrbit(const glm::vec3& target);
};
