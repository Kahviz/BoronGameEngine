Texture2D fontTexture : register(t0);
SamplerState fontSampler : register(s0);

struct PS_INPUT {
    float4 color : COLOR;
    float4 position : SV_POSITION;
    float2 guiPos : TEXCOORD1;
    float2 uv : TEXCOORD;
};

float4 main(PS_INPUT input) : SV_TARGET {
    float alpha = fontTexture.Sample(fontSampler, input.uv).r;
    alpha = min(input.color.a, alpha);
    
    return float4(input.color.rgb, alpha);
}