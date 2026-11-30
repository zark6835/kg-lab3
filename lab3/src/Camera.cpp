#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

glm::vec3 Camera::front() const {
    // Напрямок погляду зі сферичних кутів yaw/pitch
    glm::vec3 f;
    f.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    f.y = sin(glm::radians(pitch));
    f.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    return glm::normalize(f);
}

glm::vec3 Camera::right() const { return glm::normalize(glm::cross(front(), glm::vec3(0, 1, 0))); }
glm::vec3 Camera::up() const { return glm::normalize(glm::cross(right(), front())); }

glm::mat4 Camera::view() const {
    // Матриця вигляду: перехід зі світових координат у систему координат камери
    return glm::lookAt(position, position + front(), glm::vec3(0, 1, 0));
}

glm::mat4 Camera::projection(float aspect) const {
    // Матриця перспективної проєкції
    return glm::perspective(glm::radians(fov), aspect, 0.1f, 600.0f);
}

void Camera::move(Move dir, float dt, bool fast) {
    float v = speed * dt * (fast ? 4.0f : 1.0f);
    if (orbitMode) {
        // в режимі огляду W/S наближають і віддаляють камеру
        if (dir == FORWARD) orbitDistance = std::max(1.5f, orbitDistance - v);
        if (dir == BACKWARD) orbitDistance += v;
        return;
    }
    switch (dir) {
        case FORWARD:  position += front() * v; break;
        case BACKWARD: position -= front() * v; break;
        case LEFT:     position -= right() * v; break;
        case RIGHT:    position += right() * v; break;
        case UP:       position += glm::vec3(0, 1, 0) * v; break;
        case DOWN:     position -= glm::vec3(0, 1, 0) * v; break;
    }
}

void Camera::rotate(float dx, float dy) {
    yaw += dx * sensitivity;
    pitch = std::clamp(pitch + dy * sensitivity, -89.0f, 89.0f);
}

void Camera::zoom(float scroll) { fov = std::clamp(fov - scroll * 2.0f, 15.0f, 80.0f); }

void Camera::updateOrbit(const glm::vec3& target) {
    orbitTarget = target;
    position = target - front() * orbitDistance;
}
