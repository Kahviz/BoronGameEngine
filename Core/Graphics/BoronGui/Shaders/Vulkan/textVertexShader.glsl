#version 450

layout(push_constant) uniform ViewportPushConstant {
    vec2 viewportSize;
} viewport;

layout(location = 0) in vec4 inColor;
layout(location = 1) in vec2 inPosition;
layout(location = 2) in vec2 inGuiPos;
layout(location = 3) in vec2 inUV;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec2 fragUV;

void main() {
    vec2 pixelPos = inGuiPos + inPosition;

    vec2 ndc;
    ndc.x = (pixelPos.x / viewport.viewportSize.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (pixelPos.y / viewport.viewportSize.y) * 2.0;

    gl_Position = vec4(ndc, 0.0, 1.0);
    fragColor = inColor;
    fragUV = inUV;
}