#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject
{
    float   size;
    mat4    model;
    mat4    view;
    mat4    proj;
    vec4    color;
} ubo;

out gl_PerVertex
{
    float gl_PointSize;
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;

layout(location = 0) out vec4 colorMod;

void main()
{
    colorMod = ubo.color;
    gl_PointSize = ubo.size;
    gl_Position = ubo.proj * ubo.view * ubo.model * vec4(inPosition, 1.0);
}