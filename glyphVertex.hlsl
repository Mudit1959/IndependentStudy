#include "ShaderInclude.hlsli"

cbuffer GlyphData : register(b0)
{
    float widthToHeightRatio;
    float lineHeight;
    float2 jumpUV;

    float2 onePixelSize;
    float2 wholeOffset;
}

struct sbData
{
    int atlasValue;
    float kerning;
};

StructuredBuffer<sbData> glyphs : register(t0);


GlyphVertexToPixel main(uint glyphNum : SV_InstanceID, uint vertexNum : SV_VertexID ) 
{
    GlyphVertexToPixel output;
    
    // Calculate the four uv corners from the vertex id
    // V0 --- V1
    // V2 --- V3
    //  V0 - 0,0
    //  V1 - 1,0 
    //  V2 - 0,1! 
    //  V3 - 1,1! 
    output.uv.x = vertexNum % 2 ;
    output.uv.y = vertexNum / 2;
    
    // Before editing the UVs any further, save them as the vertex value
    // Sets up a box with the top left as the anchor point
    // Now remember, the box follows normal cartesian coordinates, which means the y value will decrease as I go from top left to bottom right
    // The depth-buffer (z-buffer) should be disabled at this point.
    // Remember to always set W to 1!
    float4 finalPos = float4(output.uv.x, output.uv.y * -1, 0, 1);
    
    // Adjust the X UV coordinate appropriately to sample correctly
    output.uv.x = (glyphs[glyphNum].atlasValue * jumpUV.x) + (output.uv.x * jumpUV.x);
    
    // Scale the glyph to its desired pixel values. 
    float2 glyphPixelSize = float2(widthToHeightRatio * lineHeight, lineHeight);
    float newX = finalPos.x * glyphPixelSize.x;
    float newY = finalPos.y * glyphPixelSize.y;
    
    // Apply any rotation here
    finalPos.x = newX;
    finalPos.y = newY;
    
    // Scale the x and y values to match the screen homogenous pixel width and height 
    finalPos.x *= onePixelSize.x;
    finalPos.y *= onePixelSize.y;
    
    // Calculate the offset of each glyph
    // Add an additional horizontal offset depending on the order of the glyph in the string
    // This is where kerning support will be added
    
    
    finalPos.x += -1 + (wholeOffset.x * onePixelSize.x) + (glyphNum * glyphPixelSize.x * onePixelSize.x);
    finalPos.y += 1 - (wholeOffset.y * onePixelSize.y);
    
    output.screenPosition = finalPos;
	
	return output;
}