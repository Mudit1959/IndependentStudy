#pragma once

#include <DirectXMath.h>

// --------------------------------------------------------
// A vertex defines a point in space. 
// It can have additional data attached to it, such as color, surface normal, texture information. 
// Essentially, a chunk of memory with all the data necessary to render a specific point in space. 
// --------------------------------------------------------
struct Vertex
{
	DirectX::XMFLOAT3 Position;	    // The local position of the vertex
	DirectX::XMFLOAT2 UV;			// The X and Y UV coordinates -> goes from 0 to 1 (left to right & up to down)
};

struct Box_VS_Data 
{
	DirectX::XMFLOAT2 offset;
	DirectX::XMFLOAT2 onePixelSize;

	DirectX::XMFLOAT2 boxSize;
	float opacity;
	float angle;

	DirectX::XMFLOAT3 color; // -> from 0 to 255
	float inverseSmoothIntensity; // 0 to 20 -> closer to 20, the sharper the to and bottom edges of the box are.
};

struct Ripple_VS_Data 
{
	DirectX::XMFLOAT2 onePixelSize;
	DirectX::XMFLOAT2 backgroundSize;
};

struct Ripple_CalcPS_Data 
{
	float damping;
};

struct Ripple_DisplayPS_Data 
{
	DirectX::XMFLOAT3 color;
};

struct CornerO_PS_Data 
{
	float flipX; // Using absolute values in the pixel shader and subtraction, can easily flip X or Y appearance by passing in 1 or 0?
	float flipY; 
	float opacityPercentage;
};
