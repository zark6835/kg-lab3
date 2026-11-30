#version 330 core
// Сяйво зорі: одна точка в центрі зорі, переведена у простір камери
uniform vec3 center;
uniform mat4 view;

void main() {
    gl_Position = view * vec4(center, 1.0);
}
