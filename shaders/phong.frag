#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D diffuseTexture;
uniform vec3 viewPos;

// --- Swiatlo sloneczne (directional) - swiatlo wpadajace przez okno ---
uniform vec3 sunDirection;
uniform vec3 sunColor;
uniform float sunIntensity;

// --- Lampa (point light) - drugie zrodlo swiatla wewnatrz pokoju ---
uniform vec3 lampPosition;
uniform vec3 lampColor;
uniform float lampIntensity;
uniform float lampConstant;
uniform float lampLinear;
uniform float lampQuadratic;

uniform vec3 ambientColor;   // bardzo slabe oswietlenie otoczenia, zeby nic nie bylo czarne
uniform float shininess;     // "ostrosc" odbicia specular (polysk materialu)

vec3 calcDirectionalLight(vec3 normal, vec3 viewDir) {
    vec3 lightDir = normalize(-sunDirection);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    vec3 diffuse = diff * sunColor * sunIntensity;
    vec3 specular = spec * sunColor * sunIntensity * 0.3;

    return diffuse + specular;
}

vec3 calcPointLight(vec3 normal, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(lampPosition - fragPos);
    float distance = length(lampPosition - fragPos);
    float attenuation = 1.0 / (lampConstant + lampLinear * distance + lampQuadratic * distance * distance);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    vec3 diffuse = diff * lampColor * lampIntensity;
    vec3 specular = spec * lampColor * lampIntensity * 0.5;

    return (diffuse + specular) * attenuation;
}

void main() {
    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 lighting = ambientColor;
    lighting += calcDirectionalLight(normal, viewDir);
    lighting += calcPointLight(normal, FragPos, viewDir);

    vec4 texColor = texture(diffuseTexture, TexCoord);
    vec3 result = lighting * texColor.rgb;

    FragColor = vec4(result, texColor.a);
}
