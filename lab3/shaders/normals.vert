#version 330 core
// Візуалізація нормалей: передає світові позицію та нормаль у геометричний шейдер
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 model;

out vec3 vNormal;

void main() {
    vNormal = normalize(mat3(transpose(inverse(model))) * aNormal);
    gl_Position = model * vec4(aPos, 1.0);
}
