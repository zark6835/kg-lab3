#version 330 core
uniform vec3 center;
uniform mat4 view;

void main() {
    gl_Position = view * vec4(center, 1.0);
}
