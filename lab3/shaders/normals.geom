#version 330 core
// Геометричний шейдер: з кожної вершини трикутника будує відрізок уздовж нормалі
layout(triangles) in;
layout(line_strip, max_vertices = 6) out;

uniform mat4 view;
uniform mat4 projection;
uniform float normalLength;

in vec3 vNormal[];

void main() {
    for (int i = 0; i < 3; ++i) {
        vec4 p = gl_in[i].gl_Position;
        gl_Position = projection * view * p;
        EmitVertex();
        gl_Position = projection * view * (p + vec4(vNormal[i] * normalLength, 0.0));
        EmitVertex();
        EndPrimitive();
    }
}
