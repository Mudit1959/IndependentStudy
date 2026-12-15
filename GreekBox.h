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
// Capital | Pillar | Base | Meander/Banner | Background
// 
// Order of rendering 
// Background | Meander |  Pillar | Capital | Base
// 
// By replicating this over and over again, I could have different visuals for the same genre
// The vertex shader would then take an additional texture-set value (ionic, doric, corinthian) to specify the style to use
// The size of each set must be a constant value
// The attributes of the one big texture are stored as macros.


#define GOLDEN_RATIO 1.618f

#define TOTAL_WIDTH_TO_ANTA_RATIO 5.5f
#define CAPITAL_ANTA_HEIGHT_TO_WIDTH 0.72f
#define BASE_ANTA_HEIGHT_TO_WIDTH 0.9f
#define PILLAR_WIDTH_TO_ANTA_RATIO 0.67f;
#define PILLAR_HEIGHT_TO_WIDTH 8.29f

#define TEXTURE_SET_SIZE 6
#define TEXTURE_SET_NUM 1
#define GREEK_SB_MAX_SIZE 9
#define TEXTURE_MAP_RAW_SIZE_X 3210.0f
#define TEXTURE_MAP_RAW_SIZE_Y 3250.0f

enum T
{
	Capital = 0,
	PillarL = 1,
	PillarR = 2,
	Base = 3,
	Background = 4,
	Banner = 5
};

struct greek_SB_Data 
{
	DirectX::XMFLOAT2 elementRatioOffset; // how is this element positioned within the box, based on ratios of the box?
	//DirectX::XMFLOAT2 elementPixelOffset; // any additional pixel offsets to add?
	
	DirectX::XMFLOAT2 elementRatioSize; // in defined ratios, how big is the element on screen?
	//DirectX::XMFLOAT2 elementPixelSizeAdd; // how many pixel should be added to the size?

	DirectX::XMINT2 styleTexIndex;
	DirectX::XMINT2 scrollFlip;

};

struct greek_Textures_SB_Data 
{
	DirectX::XMFLOAT2 textureScaledSize; // what is the size of the texture for this element in pixels on the map?
	DirectX::XMFLOAT2 textureScaledOffset; // which part of the map is this texture located? Offset along the y-axis in this case. 
};

struct greek_VS_CB_Data 
{
	DirectX::XMFLOAT2 screenOnePixelSize; // To scale and offset the entire textbox accurately.
	DirectX::XMFLOAT2 textboxOffset; // where on the screen is the entire textbox?
	float antaWidth;
	int textureSetSize;
};

struct greek_PS_CB_Data 
{
	float time; // cannot interpolate this in the vertex shader -> woul lead to incorrect results
};


class GreekBox
{
public:
	GreekBox(float wIn);
	~GreekBox();

	void CreateSB();
	void SetConstants();

	void CreateSampler();
	void LoadShaders();
	void SetScaling(float wIn);
	void SetOffset(float x, float y);
	void CalcTextureMapOnePixel();

	void Draw();
	void Update(float deltaTime);
	
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> textureMapSRV;

private:
	// -- VARIABLES TO TRACK THE SIZE OF THE BOX AND ITS ELEMENTS -- 
	// -- NOTE: all width and height variables APART from anta width are ratios!
	// The entire textbox is scaled according to the anta's width. 
	// There are 9 elements to 
	// 
	// Instead of having all 9 elements rendered at once, we can render the background, then group the meanders in 2, then group the 6 elements
	// but it is too complex and unnecessary at the moment. The perceived advantage is reducing the size of the structured buffer, and no.of CPU calculations. However, the disadavntage would be multiple memcpy calls for each textbox!
	
	const float antaWidthR = 1;
	float antaWidth; // Fed into the vertex shader and multiplied with the provided ratio for each vertex. Potentially faster, and less code on CPU side 
	float totalWidthR, totalHeightR;
	float meanderHeightR, pillarHeightR, antaBaseHeightR, antaCapitalHeightR, pillarWidthR;
	
	// Track the offset of the box from a top-left and a center anchor. 
	// In the current setup, all elements of the box are generated at the top-left corner of the box with top-left anchors and are offsetted accordingly too. 
	float leftAnchorOffset, centerAnchorOffset;

	// To sample from the texture map, all the raw sizes and offsets should be stored. 
	// This will be multiplied with the one pixel ratio in the vertex shader to yield the correct UV coordinates.
	// Both X and Y values need to be stored, thus multiplied by 2
	// Use mod in shader to add scrolling effect
	// Capital | Pillars - 2 | Base | Background | Meander/Banner 
	const int numTextures = TEXTURE_SET_SIZE * TEXTURE_SET_NUM;
	const float texturesRawSizes[TEXTURE_SET_SIZE * TEXTURE_SET_NUM * 2] = { 
		2000,1440, // Capital Width, Height
		275, 2280, // Left Pillar
		275, 2280, // Right Pillar
		2000, 1800, // Base
		500, 500, // Background
		600, 100

	};
	const float texturesRawOffsets[TEXTURE_SET_SIZE * TEXTURE_SET_NUM * 2] = { 
		0,0, // Capital Top-Left X,Y
		2010, 0, // Left Pillar
		2310, 0, // Right Pillar
		0, 1450, // Base
		1000, 2400, // Background
		2610, 0 // Meander/Banner
	};
	//And finally, a way to store the onePixel ratio along X and Y axis for the texture map
	DirectX::XMFLOAT2 textureMapOnePixelSize;

	// To track the offset of the box as a whole.
	DirectX::XMFLOAT2 textboxOffset;

	int loopCounter; // reusable loop counter -> while initializing preLoad data for the structured buffer
	

	// -- POINTERS --
	Microsoft::WRL::ComPtr<ID3D11Buffer> greek_Elements_SB;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> greek_Elements_SB_SRV;
	Microsoft::WRL::ComPtr<ID3D11Buffer> greek_Textures_SB;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> greek_Textures_SB_SRV;

	Microsoft::WRL::ComPtr<ID3D11Texture2D> textureMap;
	
	Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;
	greek_SB_Data* preLoad;
	greek_Textures_SB_Data* preLoadTextures;

	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader;

	greek_VS_CB_Data vertexConstants;
	greek_PS_CB_Data pixelConstants;

	float timePassed;

	// -- PATHS -- 
	std::wstring vertexPath, pixelPath;

};

