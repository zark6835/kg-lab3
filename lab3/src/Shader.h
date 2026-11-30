#pragma once
// Шейдерна програма: компіляція вершинного, (опційно) геометричного та фрагментного шейдерів
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
    GLuint id = 0;

    Shader() = default;
    Shader(const std::string& vsPath, const std::string& fsPath, const std::string& gsPath = "");

    void use() const { glUseProgram(id); }

    void setBool(const char* name, bool v) const;
    void setInt(const char* name, int v) const;
    void setFloat(const char* name, float v) const;
    void setVec3(const char* name, const glm::vec3& v) const;
    void setVec4(const char* name, const glm::vec4& v) const;
    void setMat4(const char* name, const glm::mat4& m) const;

private:
    static std::string readFile(const std::string& path);
    static GLuint compile(GLenum type, const std::string& src, const std::string& path);
};
