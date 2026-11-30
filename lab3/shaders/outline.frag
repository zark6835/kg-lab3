#version 330 core
out vec4 FragColor;

uniform vec3 color;
uniform float time;

void main() {
    float pulse = 0.75 + 0.25 * sin(time * 4.0);   // контур пульсує
    FragColor = vec4(color * pulse, 1.0);
}
