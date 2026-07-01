cbuffer SpriteCB : register(b0)
{
    float2 gOffset; // screen NDC offset
    float2 gScale;  // quad half-size scale
    float4 gTint;   // per-draw color tint
};

struct VSIn
{
    float3 pos : POSITION;
    float2 uv  : TEXCOORD0;
};

struct VSOut
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

VSOut VSMain(VSIn input)
{
    VSOut output;
    float2 worldPos = input.pos.xy * gScale + gOffset;
    output.pos = float4(worldPos, input.pos.z, 1.0f);
    output.uv = input.uv;
    return output;
}

Texture2D gTexture : register(t0);
SamplerState gSampler : register(s0);

float4 PSMain(VSOut input) : SV_TARGET
{
    return gTexture.Sample(gSampler, input.uv) * gTint;
}
