struct VS_INPUT {
    float4 color : COLOR;
    float2 position : POSITION;
    float2 uv : TEXCOORD;
};

struct VS_OUTPUT {
    float4 color : COLOR;
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ViewportBuffer : register(b0) {
    float2 viewportSize;
    float2 padding;
};

VS_OUTPUT main(VS_INPUT input) {
    VS_OUTPUT output;

    float2 ndc;
    ndc.x = (input.position.x / viewportSize.x) * 2.0f - 1.0f;
    ndc.y = 1.0f - (input.position.y / viewportSize.y) * 2.0f;

    output.position = float4(ndc, 0.0f, 1.0f);
    output.uv = input.uv;
    output.color = input.color;
    
    return output;
}