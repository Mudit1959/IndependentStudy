#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h> // For smart pointers
#include "Window.h" // For accessing Window Width and Height information
#include "WICTextureLoader.h" // For quickly loading textures

#include "Graphics.h" // To draw on screen from the object itself
#include "Vertex.h" // To define vertices

// Needed for a helper function to load pre-compiled shader files
#pragma comment(lib, "d3dcompiler.lib")
#include <d3dcompiler.h>

#include "PathHelpers.h" // For loading files 

// -- BRIEF --
// This is a class to create a dialogue box following the golden ratio, with images sampled for the top, anta capital, and anta bottom
// I will be rendering all the elements of the textbox using instanced rendering.
// This is to save verbose setup of vertex and index buffers, practice instanced rendering, and potentially optimize draw calls. 
// 
// Every element will be calculated at the top-left corner of the box and offsetted accordingly.
// The vertex shader will need to account for flipping the UV coordinates, and flipping the direction of the x offset
// Six renders -> 2 sets of 3 sharing same x-offset, different y-offsets, different textures sampled
// 
// Structured buffer -> 3 float2 height-width ratio & y-offset 
// Constant buffer -> float 1 x-offset value, float2 onePixelSize,
// Calculate y-offset by adding the heights in a loop
// Feed the max(instance ID % 3, texture override value) into the pixel shader, where it will sample a texture with different UV coordinates
// Flip UV along x axis depending on the instance ID % 3
// Add x-offset depending on instance ID % 3
//
// Organization of textures in the one big texture map
// Capital | Pillar | Base | Meander(Banner) | Background
// By replicating this over and over again, I could have different visuals for the same genre
// The vertex shader would then take an additional texture-set value (ionic, doric, corinthian) to specify the style to use
// The size of each set must be a constant value
// The attributes of the one big texture are stored as macros.


#define GOLDEN_RATIO 1.618f

#define TOTAL_WIDTH_TO_ANTA_RATIO 5.5f
#define CAPITAL_ANTA_HEIGHT_TO_WIDTH 0.74f
#define BASE_ANTA_HEIGHT_TO_WIDTH 0.8f
#define PILLAR_HEIGHT_TO_WIDTH 7.359

#define TEXTURE_SET_SIZE 5
#define TEXTURE_SET_NUM 1
#define GREEK_SB_MAX_SIZE 3

struct greek_SB_Data 
{
	DirectX::XMFLOAT2 textureElementRawSize; // yes, different for each element in the texture map
	DirectX::XMFLOAT2 textureElementRawOffset; // yes, different for each element in the texture map

	int texOverride;
	float cumulativeYOffset;
};

struct greekVS_CB_Data 
{
	DirectX::XMFLOAT2 textureMapRawSize;
	DirectX::XMFLOAT2 onePixelSize;
	
	DirectX::XMFLOAT2 totalOffset;
	float elementXOffset;
	
};


class GreekTextBox
{
public:
	GreekTextBox(float wIn);
	~GreekTextBox();

	void CreateSB();
	
	void CreateSampler();
	void LoadShaders();
	void SetScaling(float wIn);
	void SetOffset(float x, float y);

	float texElementsRawSizes[TEXTURE_SET_SIZE * TEXTURE_SET_NUM * 2] = { 10,10, 10,10, 10,10, 100,10, 10,10 };
	float texElementsRawOffsets[TEXTURE_SET_SIZE * TEXTURE_SET_NUM] = { 0 };

private:
	// -- VARIABLES TO TRACK THE SIZE OF THE BOX AND ITS ELEMENTS -- 
	int textureDataCount;
	float totalWidth, totalHeight;
	float antaWidth, meanderHeight, pillarHeight, antaBaseHeight, antaCapitalHeight;
	float leftAnchorOffset, centerAnchorOffset;

	// -- POINTERS --
	Microsoft::WRL::ComPtr<ID3D11Buffer> greekSB;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> greekSB_SRV;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> textureMap;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> textureMapSRV;
	greek_SB_Data* preLoad;

	// -- PATHS -- 
	std::wstring vsPath, psPath;

};

