#pragma once
// Опис системи Альфа Центавра: ієрархія небесних тіл, побудована на матрицях трансформації
#include "Mesh.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct Body {
    std::string name;
    Mesh* mesh = nullptr;
    GLuint texture = 0;
    float radius = 1.0f;            // масштаб моделі

    int parent = -1;                // індекс тіла, навколо якого обертається (-1 - центр мас системи)
    float orbitRadius = 0.0f;
    float orbitPeriod = 1.0f;       // секунд модельного часу на оберт
    float orbitPhase = 0.0f;        // початковий кут, градуси
    float orbitInclination = 0.0f;  // нахил площини орбіти, градуси
    float spinPeriod = 0.0f;        // період обертання навколо власної осі (0 - не обертається)
    float axialTilt = 0.0f;         // нахил осі, градуси

    // матеріал
    float emissive = 0.0f;
    float specular = 0.15f;
    float shininess = 16.0f;
    glm::vec3 atmosphere{0.0f};
    float atmosphereStrength = 0.0f;
    bool transparent = false;       // кільце з альфа-каналом
    bool castsShadow = true;
    bool selectable = true;
    bool isShip = false;

    // обчислюються кожен кадр
    glm::mat4 frame{1.0f};          // положення центру тіла (лише перенос) - для дочірніх тіл
    glm::mat4 model{1.0f};          // повна матриця моделі: перенос * нахил * обертання * масштаб
    glm::vec3 position() const { return glm::vec3(frame[3]); }
};

class SolarSystem {
public:
    std::vector<Body> bodies;
    std::vector<glm::mat4> asteroidMatrices;  // локальні матриці астероїдів
    glm::mat4 beltModel{1.0f};               // спільне обертання поясу
    int starA = -1, starB = -1, ship = -1, homePlanet = -1;

    void build(Mesh* sphere, Mesh* ring, Mesh* shipMesh,
               GLuint (*tex)(const std::string&));
    void update(float t);
};
