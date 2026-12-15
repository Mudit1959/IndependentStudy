#include "ShaderInclude.hlsli"

Texture2D<float> buffer : register(t0);
SamplerState thisSampler : register(s0);

cbuffer RippleAttr : register(b0)
{
    float3 color;
}

float4 main(RippleVertexToPixel input) : SV_TARGET
{
    float a = buffer.Sample(thisSampler, input.uv);
    a /= 255.0f;
    a = pow(a, 1.0f / 2.2f); // applying gamma correction greatly improved the final result
    
    return float4(color, min(1, a));
}