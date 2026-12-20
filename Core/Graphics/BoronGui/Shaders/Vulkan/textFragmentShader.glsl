#version 450

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 fragUV;

layout(set = 0, binding = 0) uniform sampler2D texSampler;

layout(location = 0) out vec4 outColor;

void main() {
    float alpha = texture(texSampler, fragUV).r;
    alpha = min(fragColor.a, alpha);

    outColor = vec4(fragColor.rbg,alpha);
}