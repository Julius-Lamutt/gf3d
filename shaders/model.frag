#version 450
#extension GL_ARB_separate_shader_objects : enable
#define POINT_LIGHT_MAX 50

struct DirLight
{
    vec4 direction;

    vec4 ambient;
    vec4 diffuse;
    vec4 specular;
};

struct PointLight
{
    vec4 position;

    vec4 ambient;
    vec4 diffuse;
    vec4 specular;

    float constant;
    float linear;
    float quadratic;
    float padding;
};

struct LightMap
{
    DirLight dirLight;
    PointLight pointLightList[POINT_LIGHT_MAX];
    int pointLightCount;
};

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec3 inFragPos;
layout(location = 2) in vec3 inCameraPos;
layout(location = 3) in vec3 inNormal;
layout(location = 4) in vec4 inColorMod;

layout(location = 0) out vec4 outColor;

void main()
{
    // texel
    vec4 texColor = texture(texSampler, inUV);

    // ambient
    float ambientStrength = 0.1;
    vec4 ambient = vec4(ambientStrength * vec3(1.0, 1.0, 1.0), 1.0); // light color instead of vec3

    // diffuse
    vec3 norm = normalize(inNormal);
    vec3 lightDir = normalize(vec3(0, -90, 20) - inFragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec4 diffuse = vec4(diff * vec3(1.0, 1.0, 1.0), 1.0); // light color instead of vec3

    // specular
    float specularStrength = 0.5;
    vec3 viewDir = normalize(inCameraPos - inFragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec4 specular = vec4(specularStrength * spec * vec3(1.0, 1.0, 1.0), 1.0); // light color instead of vec3

    // final color
    outColor = (ambient + diffuse + specular) * texColor * inColorMod;
}