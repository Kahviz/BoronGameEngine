Texture2D fontTexture : register(t0);
SamplerState fontSampler : register(s0);

struct PS_INPUT {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

float4 main(PS_INPUT input) : SV_TARGET {
    float alpha = fontTexture.Sample(fontSampler, input.uv).r;

    return float4(1.0f, 1.0f, 1.0f, alpha);
}