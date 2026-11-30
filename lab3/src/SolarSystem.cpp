#include "SolarSystem.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <random>

static Body makeBody(const std::string& name, Mesh* mesh, GLuint tex, float radius, int parent,
                     float orbitR, float period, float phase = 0, float incl = 0) {
    Body b;
    b.name = name; b.mesh = mesh; b.texture = tex; b.radius = radius; b.parent = parent;
    b.orbitRadius = orbitR; b.orbitPeriod = period; b.orbitPhase = phase; b.orbitInclination = incl;
    return b;
}

void SolarSystem::build(Mesh* sphere, Mesh* ring, Mesh* shipMesh,
                        GLuint (*tex)(const std::string&)) {
    // --- подвійна зоря обертається навколо спільного центру мас (0,0,0)
    Body a = makeBody("Rigil Kentaurus (Alpha Cen A)", sphere, tex("textures/star_a.png"), 1.7f, -1, 2.4f, 40.0f, 0.0f);
    a.emissive = 1.15f; a.castsShadow = false; a.spinPeriod = 30.0f;
    starA = (int)bodies.size(); bodies.push_back(a);

    Body b = makeBody("Toliman (Alpha Cen B)", sphere, tex("textures/star_b.png"), 1.2f, -1, 3.4f, 40.0f, 180.0f);
    b.emissive = 1.1f; b.castsShadow = false; b.spinPeriod = 25.0f;
    starB = (int)bodies.size(); bodies.push_back(b);

    // --- циркумбінарні планети (обертаються навколо обох зір)
    Body arida = makeBody("Arida", sphere, tex("textures/arida.png"), 0.7f, -1, 11.0f, 25.0f, 40.0f, 3.0f);
    arida.spinPeriod = 8.0f; arida.axialTilt = 10.0f;
    arida.atmosphere = {1.0f, 0.6f, 0.4f}; arida.atmosphereStrength = 0.35f;
    bodies.push_back(arida);

    Body terra = makeBody("Nova Terra", sphere, tex("textures/terra.png"), 1.0f, -1, 17.0f, 45.0f, 200.0f);
    terra.spinPeriod = 10.0f; terra.axialTilt = 23.0f; terra.specular = 0.45f; terra.shininess = 48.0f;
    terra.atmosphere = {0.35f, 0.6f, 1.0f}; terra.atmosphereStrength = 1.0f;
    homePlanet = (int)bodies.size(); bodies.push_back(terra);

    Body selena = makeBody("Selena", sphere, tex("textures/moon.png"), 0.27f, homePlanet, 2.6f, 7.0f, 0.0f, 8.0f);
    selena.spinPeriod = 7.0f; selena.specular = 0.05f;
    bodies.push_back(selena);

    Body colossus = makeBody("Colossus", sphere, tex("textures/colossus.png"), 2.6f, -1, 31.0f, 90.0f, 120.0f, 1.5f);
    colossus.spinPeriod = 6.0f; colossus.axialTilt = 24.0f; colossus.specular = 0.08f;
    colossus.atmosphere = {0.9f, 0.75f, 0.5f}; colossus.atmosphereStrength = 0.4f;
    int giant = (int)bodies.size(); bodies.push_back(colossus);

    Body rings = makeBody("Colossus rings", ring, tex("textures/ring.png"), 5.6f, giant, 0.0f, 1.0f);
    rings.axialTilt = 24.0f; rings.transparent = true; rings.selectable = false; rings.specular = 0.05f;
    bodies.push_back(rings);

    Body nyx = makeBody("Nyx", sphere, tex("textures/moon.png"), 0.42f, giant, 7.5f, 11.0f, 60.0f, 6.0f);
    nyx.spinPeriod = 11.0f; nyx.specular = 0.05f;
    bodies.push_back(nyx);

    Body kora = makeBody("Kora", sphere, tex("textures/kryos.png"), 0.32f, giant, 9.5f, 17.0f, 250.0f, -12.0f);
    kora.spinPeriod = 9.0f;
    bodies.push_back(kora);

    Body kryos = makeBody("Kryos", sphere, tex("textures/kryos.png"), 1.15f, -1, 44.0f, 150.0f, 300.0f, 6.0f);
    kryos.spinPeriod = 14.0f; kryos.axialTilt = 60.0f; kryos.specular = 0.6f; kryos.shininess = 64.0f;
    kryos.atmosphere = {0.7f, 0.85f, 1.0f}; kryos.atmosphereStrength = 0.4f;
    bodies.push_back(kryos);

    // --- корабель-розвідник на полярній орбіті Нової Терри, світить прожектором на планету
    Body sc = makeBody("Scout ship", shipMesh, tex("textures/metal.png"), 0.13f, homePlanet, 1.9f, 6.0f, 90.0f, 70.0f);
    sc.isShip = true; sc.specular = 0.8f; sc.shininess = 64.0f;
    ship = (int)bodies.size(); bodies.push_back(sc);

    // --- пояс астероїдів: 1500 екземплярів однієї моделі з випадковими матрицями
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    std::normal_distribution<float> N(0.0f, 1.0f);
    for (int i = 0; i < 1500; ++i) {
        float ang = U(rng) * 2.0f * glm::pi<float>();
        float r = 22.5f + N(rng) * 1.0f;
        float y = N(rng) * 0.35f;
        glm::mat4 m(1.0f);
        m = glm::translate(m, glm::vec3(r * cos(ang), y, -r * sin(ang)));
        m = glm::rotate(m, U(rng) * 6.28f, glm::normalize(glm::vec3(U(rng), U(rng), U(rng)) + 0.01f));
        m = glm::scale(m, glm::vec3(0.06f + 0.18f * U(rng) * U(rng)));
        asteroidMatrices.push_back(m);
    }
}

void SolarSystem::update(float t) {
    const glm::mat4 I(1.0f);
    for (Body& b : bodies) {
        glm::mat4 parentFrame = b.parent >= 0 ? bodies[b.parent].frame : I;

        // положення на орбіті: поворот площини орбіти * точка на колі
        float ang = glm::radians(b.orbitPhase) + 2.0f * glm::pi<float>() * t / b.orbitPeriod;
        glm::mat4 incl = glm::rotate(I, glm::radians(b.orbitInclination), glm::vec3(1, 0, 0));
        glm::vec3 local = glm::vec3(incl * glm::vec4(b.orbitRadius * cos(ang), 0.0f, -b.orbitRadius * sin(ang), 1.0f));
        b.frame = parentFrame * glm::translate(I, local);

        if (b.isShip) {
            // орієнтація корабля: ніс уздовж дотичної до орбіти, "верх" - від планети
            glm::vec3 tangent = glm::vec3(incl * glm::vec4(-sin(ang), 0.0f, -cos(ang), 0.0f));
            glm::vec3 up = glm::normalize(local);
            glm::mat4 orient = glm::inverse(glm::lookAt(glm::vec3(0.0f), tangent, up));
            b.model = b.frame * orient * glm::scale(I, glm::vec3(b.radius));
            continue;
        }

        float spin = b.spinPeriod > 0.0f ? 2.0f * glm::pi<float>() * t / b.spinPeriod : 0.0f;
        b.model = b.frame
                * glm::rotate(I, glm::radians(b.axialTilt), glm::vec3(0, 0, 1))   // нахил осі
                * glm::rotate(I, spin, glm::vec3(0, 1, 0))                        // добове обертання
                * glm::scale(I, glm::vec3(b.radius));                             // розмір
    }
    // пояс астероїдів повільно обертається як ціле
    beltModel = glm::rotate(I, 2.0f * glm::pi<float>() * t / 120.0f, glm::vec3(0, 1, 0));
}
