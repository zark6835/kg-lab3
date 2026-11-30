// Лабораторна робота №3 з комп'ютерної графіки
// «Модель зоряної системи Альфа Центавра»: OpenGL 3.3 Core, GLFW, GLAD, GLM, stb_image
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Camera.h"
#include "Mesh.h"
#include "Shader.h"
#include "ShadowMap.h"
#include "SolarSystem.h"
#include "Texture.h"

#include <cstdio>
#include <iostream>
#include <map>
#include <stdexcept>

// ------------------------------------------------------------------ стан програми
int winW = 1280, winH = 720;
Camera camera;
SolarSystem sys;

float simTime = 0.0f;      // модельний час
float timeScale = 1.0f;
bool paused = false;
bool lightOn[3] = {true, true, true};  // зоря A, зоря B, прожектор корабля
bool shadowsOn = true;
bool glowOn = true;
bool normalsOn = false;
int selected = -1;         // вибране тіло (контур через буфер трафарету)

bool rmbDown = false;
double lastX = 0, lastY = 0;

// ------------------------------------------------------------------ кешування текстур
GLuint textureCached(const std::string& path) {
    static std::map<std::string, GLuint> cache;
    auto it = cache.find(path);
    if (it != cache.end()) return it->second;
    GLuint t = loadTexture(path, path.find("ring") != std::string::npos);
    cache[path] = t;
    return t;
}

// ------------------------------------------------------------------ обробка введення
void selectNext() {
    int n = (int)sys.bodies.size();
    for (int k = 1; k <= n; ++k) {
        int i = (selected + k) % n;
        if (sys.bodies[i].selectable) { selected = i; break; }
    }
    const Body& b = sys.bodies[selected];
    camera.orbitDistance = b.isShip ? 1.2f : b.radius * 4.0f + 2.0f;
    std::cout << "Selected: " << b.name << std::endl;
}

void keyCallback(GLFWwindow* w, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    switch (key) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(w, true); break;
        case GLFW_KEY_TAB: selectNext(); break;
        case GLFW_KEY_F:
            if (selected < 0) break;
            camera.orbitMode = !camera.orbitMode;
            if (camera.orbitMode) {
                // дивимось на об'єкт з боку зір, трохи збоку - видно межу дня і ночі
                glm::vec3 p = sys.bodies[selected].position();
                if (glm::length(p) > 5.0f) {
                    camera.yaw = glm::degrees(atan2(p.z, p.x)) + 40.0f;
                    camera.pitch = -15.0f;
                }
            }
            break;
        case GLFW_KEY_X: selected = -1; camera.orbitMode = false; break;
        case GLFW_KEY_1: lightOn[0] = !lightOn[0]; break;
        case GLFW_KEY_2: lightOn[1] = !lightOn[1]; break;
        case GLFW_KEY_3: lightOn[2] = !lightOn[2]; break;
        case GLFW_KEY_T: shadowsOn = !shadowsOn; break;
        case GLFW_KEY_G: glowOn = !glowOn; break;
        case GLFW_KEY_N: normalsOn = !normalsOn; break;
        case GLFW_KEY_P: paused = !paused; break;
        case GLFW_KEY_EQUAL: timeScale *= 2.0f; break;
        case GLFW_KEY_MINUS: timeScale *= 0.5f; break;
        case GLFW_KEY_R: camera = Camera(); selected = -1; break;
    }
}

void mouseButtonCallback(GLFWwindow* w, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        rmbDown = action == GLFW_PRESS;
        glfwGetCursorPos(w, &lastX, &lastY);
    }
}

void cursorCallback(GLFWwindow*, double x, double y) {
    if (rmbDown) camera.rotate((float)(x - lastX), (float)(lastY - y));
    lastX = x;
    lastY = y;
}

void scrollCallback(GLFWwindow*, double, double dy) { camera.zoom((float)dy); }

void framebufferCallback(GLFWwindow*, int w, int h) {
    winW = w;
    winH = h;
    glViewport(0, 0, w, h);
}

void processInput(GLFWwindow* w, float dt) {
    bool fast = glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS) camera.move(Camera::FORWARD, dt, fast);
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS) camera.move(Camera::BACKWARD, dt, fast);
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS) camera.move(Camera::LEFT, dt, fast);
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS) camera.move(Camera::RIGHT, dt, fast);
    if (glfwGetKey(w, GLFW_KEY_E) == GLFW_PRESS) camera.move(Camera::UP, dt, fast);
    if (glfwGetKey(w, GLFW_KEY_Q) == GLFW_PRESS) camera.move(Camera::DOWN, dt, fast);
    // стрілки - поворот камери без миші
    float r = 90.0f * dt / camera.sensitivity;
    if (glfwGetKey(w, GLFW_KEY_LEFT) == GLFW_PRESS) camera.rotate(-r, 0);
    if (glfwGetKey(w, GLFW_KEY_RIGHT) == GLFW_PRESS) camera.rotate(r, 0);
    if (glfwGetKey(w, GLFW_KEY_UP) == GLFW_PRESS) camera.rotate(0, r * 0.6f);
    if (glfwGetKey(w, GLFW_KEY_DOWN) == GLFW_PRESS) camera.rotate(0, -r * 0.6f);
}

// ------------------------------------------------------------------ геометрія скайбокса
GLuint createSkyboxVao() {
    float v[] = {
        -1, 1,-1, -1,-1,-1,  1,-1,-1,  1,-1,-1,  1, 1,-1, -1, 1,-1,
        -1,-1, 1, -1,-1,-1, -1, 1,-1, -1, 1,-1, -1, 1, 1, -1,-1, 1,
         1,-1,-1,  1,-1, 1,  1, 1, 1,  1, 1, 1,  1, 1,-1,  1,-1,-1,
        -1,-1, 1, -1, 1, 1,  1, 1, 1,  1, 1, 1,  1,-1, 1, -1,-1, 1,
        -1, 1,-1,  1, 1,-1,  1, 1, 1,  1, 1, 1, -1, 1, 1, -1, 1,-1,
        -1,-1,-1, -1,-1, 1,  1,-1,-1,  1,-1,-1, -1,-1, 1,  1,-1, 1};
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
    return vao;
}

// ------------------------------------------------------------------ малювання сцени
// Малює всі тіла поточним шейдером (основний прохід або прохід тіней)
void drawBodies(const Shader& sh, bool shadowPass, Mesh& asteroid, GLuint rockTex) {
    sh.setBool("instanced", false);
    for (size_t i = 0; i < sys.bodies.size(); ++i) {
        const Body& b = sys.bodies[i];
        if (shadowPass && !b.castsShadow) continue;
        if (!shadowPass && b.transparent) continue;   // прозорі - окремо, після непрозорих

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, b.texture);
        sh.setMat4("model", b.model);
        sh.setBool("useAlpha", b.transparent);
        if (!shadowPass) {
            sh.setFloat("emissive", b.emissive);
            sh.setFloat("specularStrength", b.specular);
            sh.setFloat("shininess", b.shininess);
            sh.setVec3("atmosphereColor", b.atmosphere);
            sh.setFloat("atmosphereStrength", b.atmosphereStrength);
            // вибране тіло записує 1 у буфер трафарету
            glStencilMask((int)i == selected ? 0xFF : 0x00);
        }
        if (shadowPass && b.transparent) glDisable(GL_CULL_FACE);
        b.mesh->draw();
        if (shadowPass && b.transparent) glEnable(GL_CULL_FACE);
    }
    if (shadowPass) return;   // дрібні астероїди тіней не відкидають
    glStencilMask(0x00);

    // пояс астероїдів - інстансоване малювання
    glBindTexture(GL_TEXTURE_2D, rockTex);
    sh.setBool("instanced", true);
    sh.setBool("useAlpha", false);
    sh.setMat4("model", sys.beltModel);
    sh.setFloat("emissive", 0.0f);
    sh.setFloat("specularStrength", 0.1f);
    sh.setFloat("shininess", 8.0f);
    sh.setFloat("atmosphereStrength", 0.0f);
    asteroid.drawInstanced();
    sh.setBool("instanced", false);
}

void drawTransparent(const Shader& sh) {
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (const Body& b : sys.bodies) {
        if (!b.transparent) continue;
        glBindTexture(GL_TEXTURE_2D, b.texture);
        sh.setMat4("model", b.model);
        sh.setBool("useAlpha", true);
        sh.setFloat("emissive", 0.0f);
        sh.setFloat("specularStrength", b.specular);
        sh.setFloat("shininess", b.shininess);
        sh.setFloat("atmosphereStrength", 0.0f);
        b.mesh->draw();
    }
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
}

int main() {
    if (!glfwInit()) {
        std::cerr << "GLFW init failed" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow* window = glfwCreateWindow(winW, winH, "Lab 3 - Alpha Centauri system", nullptr, nullptr);
    if (!window) {
        std::cerr << "Window creation failed" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "GLAD init failed" << std::endl;
        return -1;
    }
    glfwGetFramebufferSize(window, &winW, &winH);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetFramebufferSizeCallback(window, framebufferCallback);

    try {
        // ---------------- шейдери
        Shader scene("shaders/scene.vert", "shaders/scene.frag");
        Shader depth("shaders/depth.vert", "shaders/depth.frag", "shaders/depth.geom");
        Shader skybox("shaders/skybox.vert", "shaders/skybox.frag");
        Shader outline("shaders/outline.vert", "shaders/outline.frag");
        Shader glow("shaders/glow.vert", "shaders/glow.frag", "shaders/glow.geom");
        Shader normals("shaders/normals.vert", "shaders/normals.frag", "shaders/normals.geom");

        // ---------------- моделі
        Mesh sphere = Mesh::loadObj("models/sphere.obj");
        Mesh ring = Mesh::loadObj("models/ring.obj");
        Mesh asteroid = Mesh::loadObj("models/asteroid.obj");
        Mesh shipMesh = Mesh::loadObj("models/ship.obj");

        // ---------------- сцена
        sys.build(&sphere, &ring, &shipMesh, textureCached);
        asteroid.setInstances(sys.asteroidMatrices);
        GLuint rockTex = textureCached("textures/rock.png");
        GLuint skyTex = loadCubemap({"textures/skybox/right.png", "textures/skybox/left.png",
                                     "textures/skybox/top.png", "textures/skybox/bottom.png",
                                     "textures/skybox/front.png", "textures/skybox/back.png"});
        GLuint skyVao = createSkyboxVao();
        GLuint pointVao;                         // порожній VAO для білборда сяйва
        glGenVertexArrays(1, &pointVao);

        // ---------------- карти тіней для двох зір
        ShadowMap shadows[2];
        shadows[0].init(2048);
        shadows[1].init(2048);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glEnable(GL_MULTISAMPLE);
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

        std::cout << "--- Controls ---\n"
                     "W/A/S/D, Q/E - fly camera (Shift - faster)\n"
                     "Right mouse drag or arrows - look around, wheel - zoom\n"
                     "Tab - select next body (stencil outline), F - follow selected, X - deselect\n"
                     "1 / 2 / 3 - toggle star A / star B / ship spotlight\n"
                     "T - shadows, G - star glow, N - normals (geometry shader)\n"
                     "P - pause, +/- - time speed, R - reset camera, Esc - exit\n";

        float lastFrame = (float)glfwGetTime();
        float fpsTimer = 0.0f;
        int frames = 0;

        while (!glfwWindowShouldClose(window)) {
            float now = (float)glfwGetTime();
            float dt = now - lastFrame;
            lastFrame = now;
            processInput(window, dt);
            if (!paused) simTime += dt * timeScale;

            // ---------- 1. оновлення матриць усіх тіл
            sys.update(simTime);
            if (camera.orbitMode && selected >= 0) camera.updateOrbit(sys.bodies[selected].position());

            const Body& sA = sys.bodies[sys.starA];
            const Body& sB = sys.bodies[sys.starB];
            const Body& ship = sys.bodies[sys.ship];
            glm::vec3 lightPos[2] = {sA.position(), sB.position()};
            glm::vec3 lightCol[2] = {{1.0f, 0.95f, 0.85f}, {1.0f, 0.7f, 0.45f}};
            float lightPower[2] = {1.35f, 0.9f};

            // ---------- 2. прохід тіней: глибина з точки зору кожної зорі в кубічну карту
            if (shadowsOn) {
                depth.use();
                glCullFace(GL_FRONT);   // у карту глибини пишемо тильні грані - без "акне" на освітленому боці
                for (int l = 0; l < 2; ++l) {
                    if (!lightOn[l]) continue;
                    glViewport(0, 0, shadows[l].size, shadows[l].size);
                    glBindFramebuffer(GL_FRAMEBUFFER, shadows[l].fbo);
                    glClear(GL_DEPTH_BUFFER_BIT);
                    auto mats = shadows[l].faceMatrices(lightPos[l]);
                    for (int f = 0; f < 6; ++f) {
                        std::string name = "shadowMatrices[" + std::to_string(f) + "]";
                        depth.setMat4(name.c_str(), mats[f]);
                    }
                    depth.setVec3("lightPos", lightPos[l]);
                    depth.setFloat("farPlane", shadows[l].farPlane);
                    depth.setInt("diffuseTex", 0);
                    drawBodies(depth, true, asteroid, rockTex);
                }
                glCullFace(GL_BACK);
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }

            // ---------- 3. основний прохід
            glViewport(0, 0, winW, winH);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glStencilMask(0xFF);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

            float aspect = winH > 0 ? (float)winW / winH : 1.0f;
            glm::mat4 view = camera.view();
            glm::mat4 proj = camera.projection(aspect);

            scene.use();
            scene.setMat4("view", view);
            scene.setMat4("projection", proj);
            scene.setVec3("viewPos", camera.position);
            scene.setFloat("ambient", 0.05f);
            scene.setInt("diffuseTex", 0);
            scene.setInt("shadowMap0", 1);
            scene.setInt("shadowMap1", 2);
            scene.setBool("shadowsEnabled", shadowsOn);
            scene.setFloat("farPlane", shadows[0].farPlane);
            for (int l = 0; l < 2; ++l) {
                std::string p = "lights[" + std::to_string(l) + "].";
                scene.setVec3((p + "position").c_str(), lightPos[l]);
                scene.setVec3((p + "color").c_str(), lightCol[l]);
                scene.setFloat((p + "intensity").c_str(), lightPower[l]);
                scene.setBool((p + "enabled").c_str(), lightOn[l]);
            }
            // прожектор корабля спрямований на центр планети
            glm::vec3 shipPos = ship.position();
            glm::vec3 spotDir = glm::normalize(sys.bodies[sys.homePlanet].position() - shipPos);
            scene.setVec3("spot.position", shipPos);
            scene.setVec3("spot.direction", spotDir);
            scene.setVec3("spot.color", glm::vec3(0.4f, 1.0f, 0.9f));
            scene.setFloat("spot.intensity", 1.8f);
            scene.setFloat("spot.cutOff", cos(glm::radians(12.0f)));
            scene.setFloat("spot.outerCutOff", cos(glm::radians(20.0f)));
            scene.setBool("spot.enabled", lightOn[2]);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_CUBE_MAP, shadows[0].depthCubemap);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_CUBE_MAP, shadows[1].depthCubemap);
            glActiveTexture(GL_TEXTURE0);

            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            drawBodies(scene, false, asteroid, rockTex);
            drawTransparent(scene);

            // ---------- 4. скайбокс (кубічна карта) - за всіма об'єктами
            glDepthFunc(GL_LEQUAL);
            glDisable(GL_CULL_FACE);
            skybox.use();
            skybox.setMat4("view", view);
            skybox.setMat4("projection", proj);
            skybox.setInt("skybox", 0);
            glBindTexture(GL_TEXTURE_CUBE_MAP, skyTex);
            glBindVertexArray(skyVao);
            glDrawArrays(GL_TRIANGLES, 0, 36);
            glDepthFunc(GL_LESS);
            glEnable(GL_CULL_FACE);

            // ---------- 5. контур вибраного тіла: малюємо збільшену модель там, де трафарет != 1
            if (selected >= 0) {
                const Body& b = sys.bodies[selected];
                glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
                glStencilMask(0x00);
                glDisable(GL_DEPTH_TEST);
                outline.use();
                outline.setMat4("view", view);
                outline.setMat4("projection", proj);
                float k = b.isShip ? 1.06f : 1.05f;
                outline.setMat4("model", b.model * glm::scale(glm::mat4(1.0f), glm::vec3(k)));
                outline.setVec3("color", glm::vec3(0.2f, 1.0f, 0.4f));
                outline.setFloat("time", now);
                b.mesh->draw();
                glEnable(GL_DEPTH_TEST);
                glStencilFunc(GL_ALWAYS, 1, 0xFF);
            }

            // ---------- 6. сяйво зір: точка -> білборд у геометричному шейдері
            if (glowOn) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_ONE, GL_ONE);
                glDepthMask(GL_FALSE);
                glow.use();
                glow.setMat4("view", view);
                glow.setMat4("projection", proj);
                glBindVertexArray(pointVao);
                for (int l = 0; l < 2; ++l) {
                    if (!lightOn[l]) continue;
                    const Body& s = sys.bodies[l == 0 ? sys.starA : sys.starB];
                    glow.setVec3("center", s.position());
                    glow.setFloat("size", s.radius * 3.2f);
                    glow.setVec3("color", lightCol[l] * 0.9f);
                    glDrawArrays(GL_POINTS, 0, 1);
                }
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }

            // ---------- 7. нормалі (геометричний шейдер) для планет
            if (normalsOn) {
                normals.use();
                normals.setMat4("view", view);
                normals.setMat4("projection", proj);
                for (const Body& b : sys.bodies) {
                    if (b.emissive > 0.0f || b.transparent) continue;
                    normals.setMat4("model", b.model);
                    normals.setFloat("normalLength", b.isShip ? 0.05f : 0.15f * b.radius);
                    b.mesh->draw();
                }
            }

            glfwSwapBuffers(window);
            glfwPollEvents();

            // FPS і стан у заголовку вікна
            fpsTimer += dt;
            ++frames;
            if (fpsTimer >= 0.5f) {
                char title[256];
                snprintf(title, sizeof(title),
                         "Lab 3 - Alpha Centauri | FPS %.0f | t=%.1f x%.2g | lights A:%d B:%d spot:%d | shadows:%d | %s",
                         frames / fpsTimer, simTime, timeScale, lightOn[0], lightOn[1], lightOn[2], shadowsOn,
                         selected >= 0 ? sys.bodies[selected].name.c_str() : "free camera");
                glfwSetWindowTitle(window, title);
                fpsTimer = 0.0f;
                frames = 0;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwTerminate();
    return 0;
}
