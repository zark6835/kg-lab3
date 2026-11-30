#version 330 core
in vec2 coord;
out vec4 FragColor;

uniform vec3 color;

void main() {
    float d = length(coord);
    if (d > 1.0) discard;
    float a = exp(-d * d * 6.0) * 0.9 + 0.08 / (d * 12.0 + 0.4) * (1.0 - d);
    FragColor = vec4(color * a, 1.0);   // адитивне змішування
}
