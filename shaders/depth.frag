#version 330 core
in vec4 FragPos;
in vec2 gUV;

uniform vec3 lightPos;
uniform float farPlane;
uniform bool useAlpha;
uniform sampler2D diffuseTex;

void main() {
    if (useAlpha && textureLod(diffuseTex, gUV, 4.0).a < 0.35) discard;
    gl_FragDepth = length(FragPos.xyz - lightPos) / farPlane;
}
