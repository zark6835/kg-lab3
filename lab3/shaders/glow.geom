#version 330 core
// Геометричний шейдер: перетворює точку на квадрат-білборд, завжди повернутий до камери
layout(points) in;
layout(triangle_strip, max_vertices = 4) out;

uniform mat4 projection;
uniform float size;

out vec2 coord;

void main() {
    vec4 c = gl_in[0].gl_Position;
    vec2 corners[4] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(-1, 1), vec2(1, 1));
    for (int i = 0; i < 4; ++i) {
        coord = corners[i];
        gl_Position = projection * (c + vec4(corners[i] * size, 0.0, 0.0));
        EmitVertex();
    }
    EndPrimitive();
}
