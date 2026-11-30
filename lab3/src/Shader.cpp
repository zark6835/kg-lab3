#include "Shader.h"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

std::string Shader::readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open shader file: " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

GLuint Shader::compile(GLenum type, const std::string& src, const std::string& path) {
    GLuint s = glCreateShader(type);
    const char* c = src.c_str();
    glShaderSource(s, 1, &c, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        throw std::runtime_error("Shader compile error in " + path + ":\n" + log);
    }
    return s;
}

Shader::Shader(const std::string& vsPath, const std::string& fsPath, const std::string& gsPath) {
    GLuint vs = compile(GL_VERTEX_SHADER, readFile(vsPath), vsPath);
    GLuint fs = compile(GL_FRAGMENT_SHADER, readFile(fsPath), fsPath);
    GLuint gs = 0;
    if (!gsPath.empty()) gs = compile(GL_GEOMETRY_SHADER, readFile(gsPath), gsPath);

    id = glCreateProgram();
    glAttachShader(id, vs);
    glAttachShader(id, fs);
    if (gs) glAttachShader(id, gs);
    glLinkProgram(id);

    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(id, sizeof(log), nullptr, log);
        throw std::runtime_error("Shader link error (" + vsPath + "):\n" + log);
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    if (gs) glDeleteShader(gs);
}

void Shader::setBool(const char* n, bool v) const { glUniform1i(glGetUniformLocation(id, n), (int)v); }
void Shader::setInt(const char* n, int v) const { glUniform1i(glGetUniformLocation(id, n), v); }
void Shader::setFloat(const char* n, float v) const { glUniform1f(glGetUniformLocation(id, n), v); }
void Shader::setVec3(const char* n, const glm::vec3& v) const { glUniform3fv(glGetUniformLocation(id, n), 1, glm::value_ptr(v)); }
void Shader::setVec4(const char* n, const glm::vec4& v) const { glUniform4fv(glGetUniformLocation(id, n), 1, glm::value_ptr(v)); }
void Shader::setMat4(const char* n, const glm::mat4& m) const {
    glUniformMatrix4fv(glGetUniformLocation(id, n), 1, GL_FALSE, glm::value_ptr(m));
}
