#include "ShaderInclude.hlsli"

Texture2D<float4> atlas : register(t0);
SamplerState linearSampler : register(s0);

float4 main(GlyphVertexToPixel input) : SV_TARGET
{
    return pow(atlas.Sample(linearSampler, input.uv), 1.0f / 2.2f);
}