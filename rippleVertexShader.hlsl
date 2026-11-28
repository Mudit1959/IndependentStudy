#include "ShaderInclude.hlsli"

cbuffer RippleData : register(b0)
{
    float2 onePixelSize;
    float2 backgroundSize;
    float4 color;
}

RippleVertexToPixel main(VertexShaderInput input)
{
	// There needs to be an ouput struct
    RippleVertexToPixel output;
    
    float4 finalPos = float4(input.localPosition, 1.0f);
    
    // Calculate the increment of one pixel one screen both along the X and Y axes
    // This is calculated one-time on the CPU-side, to make it easier on the GPU
    
    // Scaling needs to take place in two stages. 
	// The first is to scale the box according to the final pixel length and height we want. 
	// Note that the vertices provided to the vertex shader must all have their coordinates and their uvs
	// to be scaled to a unit square. Otherwise, this will not work.
	
    finalPos.x *= backgroundSize.x;
    finalPos.y *= backgroundSize.y;
    
    // Once the points have been shifted, we now apply the single pixel ratio calculated for each axis 
	// to correctly map it on screen.
	// This is the 'second scaling'. - costed me 1 hour to figure out
    finalPos.x *= onePixelSize.x;
    finalPos.y *= onePixelSize.y;
    
    // Then Translate -> using the single pixel increments calculated before, translate the vertices
	// The vertices are translated from the top left corner of the screen, with positive X to the right, and positive Y going down.
    finalPos.x += -1;
    finalPos.y += 1;
    
    output.screenPosition = finalPos;
    output.backgroundSize = (int2) backgroundSize;
    output.uv = input.uv;
    output.color = color;
    
    return output;
}