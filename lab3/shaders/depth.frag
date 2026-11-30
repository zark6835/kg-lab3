#version 330 core
// Записує лінійну відстань від джерела світла до фрагмента (нормовану на farPlane)
in vec4 FragPos;
in vec2 gUV;

uniform vec3 lightPos;
uniform float farPlane;
uniform bool useAlpha;
uniform sampler2D diffuseTex;

void main() {
    // прозорі щілини кільця не дають тіні; розмитий mip-рівень прибирає муар від дрібних смуг
    if (useAlpha && textureLod(diffuseTex, gUV, 4.0).a < 0.35) discard;
    gl_FragDepth = length(FragPos.xyz - lightPos) / farPlane;
}
