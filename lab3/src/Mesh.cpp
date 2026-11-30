#include "Mesh.h"
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>

Mesh Mesh::loadObj(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open model: " + path);

    std::vector<glm::vec3> pos, nrm;
    std::vector<glm::vec2> tex;
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    std::map<std::tuple<int, int, int>, unsigned> cache;   // однакові v/vt/vn -> одна вершина

    std::string line;
    while (std::getline(f, line)) {
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;
        if (tag == "v") { glm::vec3 p; ss >> p.x >> p.y >> p.z; pos.push_back(p); }
        else if (tag == "vt") { glm::vec2 t; ss >> t.x >> t.y; tex.push_back(t); }
        else if (tag == "vn") { glm::vec3 n; ss >> n.x >> n.y >> n.z; nrm.push_back(n); }
        else if (tag == "f") {
            std::vector<unsigned> poly;
            std::string tok;
            while (ss >> tok) {
                int vi = 0, ti = 0, ni = 0;
                sscanf(tok.c_str(), "%d/%d/%d", &vi, &ti, &ni);
                auto key = std::make_tuple(vi, ti, ni);
                auto it = cache.find(key);
                if (it == cache.end()) {
                    Vertex v{};
                    v.position = pos[vi - 1];
                    if (ti > 0) v.uv = tex[ti - 1];
                    if (ni > 0) v.normal = nrm[ni - 1];
                    vertices.push_back(v);
                    it = cache.emplace(key, (unsigned)vertices.size() - 1).first;
                }
                poly.push_back(it->second);
            }
            // багатокутник розбивається на трикутники віялом
            for (size_t k = 1; k + 1 < poly.size(); ++k) {
                indices.push_back(poly[0]);
                indices.push_back(poly[k]);
                indices.push_back(poly[k + 1]);
            }
        }
    }
    Mesh m;
    m.upload(vertices, indices);
    return m;
}

void Mesh::upload(const std::vector<Vertex>& vertices, const std::vector<unsigned>& indices) {
    indexCount = (GLsizei)indices.size();
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glBindVertexArray(0);
}

void Mesh::setInstances(const std::vector<glm::mat4>& matrices) {
    instanceCount = (GLsizei)matrices.size();
    glBindVertexArray(vao);
    if (!instanceVbo) glGenBuffers(1, &instanceVbo);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), matrices.data(), GL_STATIC_DRAW);
    // mat4 займає 4 атрибути vec4; divisor = 1 -> нове значення для кожного екземпляра
    for (int i = 0; i < 4; ++i) {
        glEnableVertexAttribArray(3 + i);
        glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(sizeof(glm::vec4) * i));
        glVertexAttribDivisor(3 + i, 1);
    }
    glBindVertexArray(0);
}

void Mesh::draw() const {
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
}

void Mesh::drawInstanced() const {
    glBindVertexArray(vao);
    glDrawElementsInstanced(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr, instanceCount);
}
