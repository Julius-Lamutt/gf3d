#version 450
#extension GL_ARB_separate_shader_objects : enable
#define POINT_LIGHT_MAX 4

const int start1 = 9;
const int start2 = 9 + POINT_LIGHT_MAX;
const int start3 = 9 + 2 * POINT_LIGHT_MAX;
const int start4 = 9 + 3 * POINT_LIGHT_MAX;
const int start5 = 9 + 4 * POINT_LIGHT_MAX;

layout(binding = 0) uniform UniformBufferObject
{
    mat4    model;
    mat4    view;
    mat4    proj;
    vec4    color;

    vec4    cameraPos;

    vec4    lightDirection;
    vec4    dirAmbient;
    vec4    dirDiffuse;
    vec4    dirSpecular;

    vec4    lightPosition[POINT_LIGHT_MAX];
    vec4    pointAmbient[POINT_LIGHT_MAX];
    vec4    pointDiffuse[POINT_LIGHT_MAX];
    vec4    pointSpecular[POINT_LIGHT_MAX];
    vec4    pointIntensity[POINT_LIGHT_MAX];
} ubo;

out gl_PerVertex
{
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec3 outFragPos;
layout(location = 2) out vec3 outCameraPos;
layout(location = 3) out vec3 outNormal;
layout(location = 4) out vec4 outColorMod;
layout(location = 5) out vec4 outLightDirection;
layout(location = 6) out vec4 outDirAmbient;
layout(location = 7) out vec4 outDirDiffuse;
layout(location = 8) out vec4 outDirSpecular;
layout(location = start1) out vec4 outLightPosition[POINT_LIGHT_MAX];
layout(location = start2) out vec4 outPointAmbient[POINT_LIGHT_MAX];
layout(location = start3) out vec4 outPointDiffuse[POINT_LIGHT_MAX];
layout(location = start4) out vec4 outPointSpecular[POINT_LIGHT_MAX];
layout(location = start5) out vec4 outPointIntensity[POINT_LIGHT_MAX];

void main()
{
    outUV = inUV;
    outFragPos = vec3(ubo.model * vec4(inPosition, 1.0));
    outCameraPos = vec3(ubo.cameraPos);
    outNormal = inNormal;
    outColorMod = ubo.color;
    outLightDirection = ubo.lightDirection;
    outDirAmbient = ubo.dirAmbient;
    outDirDiffuse = ubo.dirDiffuse;
    outDirSpecular = ubo.dirSpecular;
    outLightPosition = ubo.lightPosition;
    outPointAmbient = ubo.pointAmbient;
    outPointDiffuse = ubo.pointDiffuse;
    outPointSpecular = ubo.pointSpecular;
    outPointIntensity = ubo.pointIntensity;
    gl_Position = ubo.proj * ubo.view * ubo.model * vec4(inPosition, 1.0);
}
