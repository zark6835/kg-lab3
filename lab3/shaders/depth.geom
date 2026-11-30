#version 330 core
// Геометричний шейдер: за один прохід розмножує кожен трикутник на 6 граней кубічної карти тіней
layout(triangles) in;
layout(triangle_strip, max_vertices = 18) out;

uniform mat4 shadowMatrices[6];

in vec2 vUV[];
out vec4 FragPos;
out vec2 gUV;

void main() {
    for (int face = 0; face < 6; ++face) {
        gl_Layer = face;   // у яку грань кубмапи малювати
        for (int i = 0; i < 3; ++i) {
            FragPos = gl_in[i].gl_Position;
            gUV = vUV[i];
            gl_Position = shadowMatrices[face] * FragPos;
            EmitVertex();
        }
        EndPrimitive();
    }
}
