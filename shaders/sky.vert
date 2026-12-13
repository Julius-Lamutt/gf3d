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

layout(binding = 0) uniform UniformBufferObject
{
    mat4    model;
    mat4    view;
    mat4    proj;
    vec4    color;
    vec4    cameraPos;
    LightMap lightMap;
} ubo;

out gl_PerVertex
{
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outColorMod;


void main()
{
    mat4 view = ubo.view;
    view[3][0] = 0.0;
    view[3][1] = 0.0;
    view[3][2] = 0.0;

    outUV = inUV;
    outNormal = vec4(inNormal, 0);
    outColorMod = ubo.color;
    gl_Position = ubo.proj * view * ubo.model * vec4(inPosition, 1.0);
}