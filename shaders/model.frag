#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec3 inFragPos;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec4 inColorMod;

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
    

    // final color
    outColor = (ambient + diffuse) * texColor * inColorMod;
}