#include "LineOfText.h"

LineOfText::LineOfText(float x, float y) 
{
	wholeOffset = DirectX::XMFLOAT2(x, y);
	timePassed = 0;
	ratioWidthToHeight = ATLAS_CELL_PIXEL_WIDTH / ATLAS_CELL_PIXEL_HEIGHT;
	lineHeight = 18;
	
	CreateStructuredBuffer();


}
void LineOfText::CreateStructuredBuffer() 
{
	// -- CREATE STRUCTURED BUFFER --
	
	// Start off with the buffer description
	sbDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE; // Strctured buffers are treated as shader resources, meaning they use t registers in the shader
	sbDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED; // Structured buffers are specified in the miscellaneous flag, not the bind flag!
	sbDesc.Usage = D3D11_USAGE_DYNAMIC; // The data of the buffer will be edited
	sbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE; // We will write to this buffer every frame, so the CPU will be editing this data
	sbDesc.ByteWidth = MAX_SB_SIZE * sizeof(sbData); // The buffer is ye big -> maximum of ... characters on screen
	sbDesc.StructureByteStride = sizeof(sbData); // MUST SPECIFY THE STRIDE SINCE IT IS A STUCTURED BUFFER

	// Preloading data
	if (glyphInfo == NULL) 
	{
		glyphInfo = new sbData[MAX_SB_SIZE];
		glyphCount = 0;
		while (*text) 
		{
			// A -> 65
			// a -> 97

			glyphInfo[glyphCount].atlasUV = DirectX::XMFLOAT2(int(*text) * 128, 0);
			glyphInfo[glyphCount].kerning = 0;
		}
	}
}
void LoadTexture(char* atlasTextureFile);
void LoadSampler();