struct VS_INPUT {
    float4 color : COLOR;
    float2 position : POSITION;
    float2 guiPos : GUIPOS;
    float2 uv : TEXCOORD;
};

struct VS_OUTPUT {
    float4 color : COLOR;
    float4 position : SV_POSITION;
    float2 guiPos : TEXCOORD1;
    float2 uv : TEXCOORD;
};

cbuffer ViewportBuffer : register(b0) {
    float2 viewportSize;
    float2 padding;
};

VS_OUTPUT main(VS_INPUT input) {
    VS_OUTPUT output;

    float2 local = input.position + 0.5f;
    float2 px = input.guiPos + local;

    float2 vp = max(viewportSize, float2(1.0f, 1.0f));
    float2 ndc = (px / vp) * 2.0f - 1.0f;
    
    output.position = float4(ndc, 0.0f, 1.0f);
    output.guiPos = input.guiPos;
    output.color = input.color;
    output.uv = input.uv;

    return output;
}