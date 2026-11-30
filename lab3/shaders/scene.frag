#version 330 core
// Освітлення Блінна-Фонга: 2 точкові джерела (зорі) з тінями + прожектор корабля
in vec3 FragPos;
in vec3 Normal;
in vec2 UV;

out vec4 FragColor;

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    bool enabled;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float cutOff;       // косинус внутрішнього кута
    float outerCutOff;  // косинус зовнішнього кута
    bool enabled;
};

uniform PointLight lights[2];
uniform SpotLight spot;
uniform samplerCube shadowMap0;
uniform samplerCube shadowMap1;
uniform bool shadowsEnabled;
uniform float farPlane;

uniform sampler2D diffuseTex;
uniform vec3 viewPos;
uniform float ambient;
uniform float specularStrength;
uniform float shininess;
uniform float emissive;            // > 0 - об'єкт світиться сам (зоря)
uniform vec3 atmosphereColor;
uniform float atmosphereStrength;
uniform bool useAlpha;

// Зсуви для згладжування країв тіні (PCF)
const vec3 offsets[20] = vec3[](
    vec3( 1, 1, 1), vec3( 1,-1, 1), vec3(-1,-1, 1), vec3(-1, 1, 1),
    vec3( 1, 1,-1), vec3( 1,-1,-1), vec3(-1,-1,-1), vec3(-1, 1,-1),
    vec3( 1, 1, 0), vec3( 1,-1, 0), vec3(-1,-1, 0), vec3(-1, 1, 0),
    vec3( 1, 0, 1), vec3(-1, 0, 1), vec3( 1, 0,-1), vec3(-1, 0,-1),
    vec3( 0, 1, 1), vec3( 0,-1, 1), vec3( 0,-1,-1), vec3( 0, 1,-1));

float shadowFactor(samplerCube map, vec3 lightPos, vec3 n, vec3 L) {
    vec3 toFrag = FragPos - lightPos;
    float current = length(toFrag);
    float bias = max(0.12 * (1.0 - dot(n, L)), 0.03);
    if (useAlpha) bias = 0.4;   // кільце не затінює саме себе
    float radius = 0.02 + 0.03 * current / farPlane;
    float s = 0.0;
    for (int i = 0; i < 20; ++i) {
        float closest = texture(map, toFrag + offsets[i] * radius).r * farPlane;
        if (current - bias > closest) s += 1.0;
    }
    return s / 20.0;
}

void main() {
    vec4 tex = texture(diffuseTex, UV);
    float alpha = useAlpha ? tex.a : 1.0;
    if (alpha < 0.02) discard;
    vec3 albedo = tex.rgb;
    vec3 V = normalize(viewPos - FragPos);

    if (emissive > 0.0) {
        // зоря: власне світіння з потемнінням до краю диска
        float mu = max(dot(normalize(Normal), V), 0.0);
        FragColor = vec4(albedo * emissive * (0.55 + 0.45 * sqrt(mu)), 1.0);
        return;
    }

    vec3 n = normalize(Normal);
    if (!gl_FrontFacing) n = -n;
    vec3 color = ambient * albedo;
    float litByStars = 0.0;

    for (int i = 0; i < 2; ++i) {
        if (!lights[i].enabled) continue;
        vec3 L = normalize(lights[i].position - FragPos);
        float d = length(lights[i].position - FragPos);
        float att = 1.0 / (1.0 + 0.002 * d + 0.0007 * d * d);
        float diff = max(dot(n, L), 0.0);
        // кільце - тонкий шар пилу: розсіює світло з обох боків
        if (useAlpha) diff = 0.35 + 0.65 * abs(dot(n, L));
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(n, H), 0.0), shininess) * specularStrength * step(0.0, dot(n, L));
        float sh = 0.0;
        if (shadowsEnabled && diff > 0.0)
            sh = (i == 0) ? shadowFactor(shadowMap0, lights[i].position, n, L)
                          : shadowFactor(shadowMap1, lights[i].position, n, L);
        vec3 radiance = lights[i].color * lights[i].intensity * att * (1.0 - sh);
        color += (albedo * diff + spec) * radiance;
        litByStars += diff * (1.0 - sh) * lights[i].intensity;
    }

    if (spot.enabled) {
        vec3 L = normalize(spot.position - FragPos);
        float d = length(spot.position - FragPos);
        float theta = dot(L, normalize(-spot.direction));
        float cone = clamp((theta - spot.outerCutOff) / (spot.cutOff - spot.outerCutOff), 0.0, 1.0);
        float att = 1.0 / (1.0 + 0.35 * d + 0.25 * d * d);
        float diff = max(dot(n, L), 0.0);
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(n, H), 0.0), shininess) * specularStrength;
        color += (albedo * diff + spec) * spot.color * spot.intensity * att * cone;
    }

    // атмосфера: світлий ореол по краю освітленої півкулі
    float rim = pow(1.0 - max(dot(n, V), 0.0), 3.0);
    color += atmosphereColor * atmosphereStrength * rim * clamp(litByStars + 0.15, 0.0, 1.0);

    FragColor = vec4(color, alpha);
}
