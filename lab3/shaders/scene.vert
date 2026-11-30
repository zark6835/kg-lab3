#version 330 core
// Основний вершинний шейдер: переводить вершини моделі у світові координати та у простір відсікання
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in mat4 aInstance;   // матриця екземпляра (лише для поясу астероїдів)

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform bool instanced;

out vec3 FragPos;
out vec3 Normal;
out vec2 UV;

void main() {
    mat4 M = instanced ? model * aInstance : model;
    vec4 world = M * vec4(aPos, 1.0);
    FragPos = world.xyz;
    Normal = mat3(transpose(inverse(M))) * aNormal;   // матриця нормалей
    UV = aUV;
    gl_Position = projection * view * world;
}
