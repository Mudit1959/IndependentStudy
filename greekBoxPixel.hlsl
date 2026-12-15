#include "ShaderInclude.hlsli"
struct Greek_Textures_SB_Data
{
    float2 textureScaledSize; // what is the size of the texture for this element in UV measure on the map?
    float2 textureScaledOffset; // which part of the map is top-left corner of this texture located? Offset along the y-axis in this case. 
};

cbuffer Greek_PS_CB_Data : register(b0)
{
    float time; 
};

StructuredBuffer<Greek_Textures_SB_Data> textureData : register(t0);
Texture2D<float4> textureMap : register(t1);
SamplerState linearSampler : register(s0);

float4 main(GreekVertexToPixel input) : SV_TARGET
{
    Greek_Textures_SB_Data data = textureData[input.textureIndex];
    
    float2 calcUV = input.uv;
    
    // Time will already be adjusted on the CPU-side. (mod 1)
    // Moreover, it should be adjusted on the CPU-side - unecessary computation for several pixels here
    // Just relax and add time here, if scroll is active (1)
    // If scroll is inactive (0), the u value will not change!
    calcUV.x += input.scrollFlip.x * frac(time) * input.scrollFlip.y;
    
    // After adding scroll, if the image should be flipped, compute that here
    // Say the image is scrolling and is flipped.
    // At time 0.2, uv 0,0 becomes 0.2, 0 and finally 0.8, 0
    // At time 0.3, uv 0,0 -> 0.3,0 -> 0.7, 0
    // At time 0.4. uv 0,0 -> 0.4, 0 -> 0.6, 0
    
    // However if the image is not flipped
    // At time 0.2, uv 0,0 becomes 0.2,
    // At time 0.3, uv 0,0 -> 0.3,0 
    // At time 0.4. uv 0,0 -> 0.4, 0 
    
    // Thus, flipping also flips the scroll!
    // Now that we have our calculations working, how do we sample the correct point in the texture?
    calcUV.x = abs(calcUV.x - abs(input.scrollFlip.y));
    calcUV.x = calcUV.x;
    float2 sampleUV = (0, 0);
    
    // First, navigate to the top-left corner of the box
    sampleUV.x += data.textureScaledOffset.x;
    sampleUV.y += data.textureScaledOffset.y;
    
    // Then the final sample, will need to use the calculated UVs as a percentage to travel along the texture and pick the correct pixel
    float2 sizedDist = float2(data.textureScaledSize.x * calcUV.x, data.textureScaledSize.y * calcUV.y);
    sampleUV.x += sizedDist.x;
    sampleUV.y += sizedDist.y;
    
    float4 c = textureMap.Sample(linearSampler, sampleUV);
    
    return c;
}