#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
};

class Mesh {
public:
    GLuint vao = 0, vbo = 0, ebo = 0, instanceVbo = 0;
    GLsizei indexCount = 0;
    GLsizei instanceCount = 0;

    static Mesh loadObj(const std::string& path);

    void setInstances(const std::vector<glm::mat4>& matrices);

    void draw() const;
    void drawInstanced() const;

private:
    void upload(const std::vector<Vertex>& vertices, const std::vector<unsigned>& indices);
};
