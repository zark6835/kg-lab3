#version 330 core
// Скайбокс: куб навколо камери, координати вершин = напрямок вибірки з кубмапи
layout(location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 projection;

out vec3 TexCoords;

void main() {
    TexCoords = aPos;
    vec4 p = projection * mat4(mat3(view)) * vec4(aPos, 1.0);   // без переносу камери
    gl_Position = p.xyww;                                       // глибина = 1.0 (найдальше)
}
