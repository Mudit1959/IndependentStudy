#include "ShaderInclude.hlsli"

struct Greek_VS_SB_Data
{
    float2 elementRatioOffset; // how is this element positioned within the box, based on ratios of the box?
    float2 elementPixelOffset; // any additional pixel offsets to add?
	
    float2 elementRatioSize; // in defined ratios, how big is the element on screen?
    float2 elementPixelSizeAdd; // how many pixel should be added to the size?

    int2 styleTexIndex;
    int2 scrollFlip;
};

StructuredBuffer<Greek_VS_SB_Data> elementList : register(t0);

cbuffer Greek_VS_Constants : register(b0)
{
    float2 screenOnePixelSize; // To scale and offset the entire textbox accurately.
    float2 textboxOffset; // where on the screen is the entire textbox? in pixels.
    float antaWidth;
    int textureSetSize;
};

GreekVertexToPixel main(uint instanceNum: SV_InstanceID, uint vertexNum : SV_VertexID)
{
    GreekVertexToPixel output;
    
    // ed -> short for element data
    Greek_VS_SB_Data ed = elementList[instanceNum];
    
    // -- SET TEXTURE INDEX --
    // Pass on the texture to sample to the pixel shader
    // All styles and textures are 0 indexed!
    output.textureIndex = (ed.styleTexIndex.x * (textureSetSize)) + ed.styleTexIndex.y;
    
    // -- CREATE CORRECT 0,0 ... 1,1 UVs -- 
    // Create the uv coordinates of the vertex -> full explanation in glyphVertex
    output.uv.x = vertexNum % 2;
    output.uv.y = vertexNum / 2;
    
    // -- SIZE ELEMENT TO SCREEN HOMOGENOUS VALUES --
    // Using the uv coordinates create an imaginary cartesian space coordinate system for the object
    // This specific shader will generate a quad, with the anchor point/origin (0,0) at the top left vertex of the quad
    // With the height extending downward and the width extending to the right. 
    float4 finalPos = (output.uv.x, output.uv.y * -1, 0.0f, 0.0f);
    
    // Size the element to its final pixel size. 
    // There are two sizing inputs. One is making the use of the ratios of the elements for sizing. The second is an optional overlap sizing.
    finalPos.x *= (ed.elementRatioSize.x * antaWidth) + ed.elementPixelSizeAdd.x;
    finalPos.y *= (ed.elementRatioSize.y * antaWidth) + ed.elementPixelSizeAdd.y;
    
    // If ANY ROTATION needs to occur, the code for that would go HERE...
    // BEFORE sizing it to the screen. 
    // Always store the results of rotations in new variables, to prevent overwriting the sizing when it still must be used. 
    
    finalPos.x *= screenOnePixelSize.x;
    finalPos.y *= screenOnePixelSize.y;
    
    // -- MOVE TO TOP LEFT OF SCREEN --
    // Moving the object to the top left corner of the screen (Screen Homogenous Coordinate for Top-Left is -1, 1)
    finalPos.x += -1;
    finalPos.y += 1; // Due to the cartesian coordinate system when calculating the size, the height decreases as we go down the quad, and so no need to subtract, just add.
    
    
    // -- CALCULATE THE OFFSET OF THE ELEMENT --
    // Three offsets :
    // Of the box as a whole (textboxOffset)
    // Within the box based on ratios (elementRatioOffset)
    // Within the box based on a pixel value (elementPixelOffset)
    // elementRatioOffset is multiplied with the antaWidth to get the pixel value. 
    float2 offset = float2(0, 0);
    offset.x = (ed.elementRatioOffset.x * antaWidth) + ed.elementPixelOffset.x + textboxOffset.x;
    offset.y = (ed.elementRatioOffset.y * antaWidth) + ed.elementPixelOffset.y + textboxOffset.y;
    
    // All of these are then multiplied with the appropriate screenPixel ratio to convert to a screen homogenous offset value
    offset.x *= screenOnePixelSize.x;
    offset.y *= screenOnePixelSize.y;
    
    // -- POSITION ELEMENT --
    // The offset value we have calculated would need to be added to the exisitng X value ( same as cartesian )
    // and subtracted from the Y value (because our coordinate system has Y be positive as it extends downwards!)
    finalPos.x += offset.x;
    finalPos.y -= offset.y;
    
    output.screenPosition = finalPos;
    output.scrollFlip = ed.scrollFlip;
    
    // At this point, we have the element of the textbox sized correctly, positioned correctly, 
    // with UV of 0,0 top left & 1,1 bottom right. We have the index of the texture to sample,
    // and two integers indicating whether the object should be scrolling and should be flipped with 1/0.
    
    return output;
    
}