#version 450
#extension GL_ARB_separate_shader_objects : enable
#define POINT_LIGHT_MAX 4

const int start1 = 9;
const int start2 = 9 + POINT_LIGHT_MAX;
const int start3 = 9 + 2 * POINT_LIGHT_MAX;
const int start4 = 9 + 3 * POINT_LIGHT_MAX;
const int start5 = 9 + 4 * POINT_LIGHT_MAX;

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec3 inFragPos;
layout(location = 2) in vec3 inCameraPos;
layout(location = 3) in vec3 inNormal;
layout(location = 4) in vec4 inColorMod;
layout(location = 5) in vec4 inLightDirection;
layout(location = 6) in vec4 inDirAmbient;
layout(location = 7) in vec4 inDirDiffuse;
layout(location = 8) in vec4 inDirSpecular;
layout(location = start1) in vec4 inLightPosition[POINT_LIGHT_MAX];
layout(location = start2) in vec4 inPointAmbient[POINT_LIGHT_MAX];
layout(location = start3) in vec4 inPointDiffuse[POINT_LIGHT_MAX];
layout(location = start4) in vec4 inPointSpecular[POINT_LIGHT_MAX];
layout(location = start5) in vec4 inPointIntensity[POINT_LIGHT_MAX];

layout(location = 0) out vec4 outColor;

vec3 calculateDirLight(vec3 normal, vec3 viewDir)
{
    // calculate light direction
    vec3 lightDirection = vec3(inLightDirection);
    vec3 lightDir = normalize(-lightDirection);

    // diffuse factor
    float diff = max(dot(normal, lightDir), 0.0);

    // specular factor
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);

    // total
    vec3 ambient = vec3(inDirAmbient);
    vec3 diffuse = vec3(inDirDiffuse) * diff;
    vec3 specular = vec3(inDirSpecular) * spec;
    return (ambient + diffuse + specular);
}

vec3 calculatePointLight(int i, vec3 normal, vec3 viewDir)
{
    // skip value if attenuation is zeroed
    vec3 zero = vec3(0.0);
    if (vec3(inPointIntensity[i]) == zero) return zero;

    // calculate light direction
    vec3 lightDir = normalize(vec3(inLightPosition[i]) - inFragPos);

    // diffuse factor
    float diff = max(dot(normal, lightDir), 0.0);

    // specular factor
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);

    // attenuation
    float distance = length(vec3(inLightPosition[i]) - inFragPos);
    float attenuation = 1.0 / (inPointIntensity[i].x + inPointIntensity[i].y * distance + inPointIntensity[i].z * (distance * distance));

    // total
    vec3 ambient = vec3(inPointAmbient[i]);
    vec3 diffuse = vec3(inPointDiffuse[i]) * diff;
    vec3 specular = vec3(inPointSpecular[i]) * spec;
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    return (ambient + diffuse + specular);
}

void main()
{
    // texel
    vec4 texColor = texture(texSampler, inUV);

    // check normal
    vec3 normal = normalize(inNormal);

    // calculate viewDir
    vec3 viewDir = normalize(inCameraPos - inFragPos);

    // value for total light
    vec3 result = vec3(0.0);

    // calculate directional light
    result += calculateDirLight(normal, viewDir);

    // calculate point lights
    for (int i = 0; i < POINT_LIGHT_MAX; i++) //POINT_LIGHT_MAX instead of 1
    {
        result += calculatePointLight(i, normal, viewDir);
    }

    // final color
    vec4 fragColor = vec4(result, 1.0);
    outColor = fragColor * (texColor * inColorMod);
}