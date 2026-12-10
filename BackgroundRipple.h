#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>

#include "Input.h"
#include "Vertex.h" // To define vertices
#include "Window.h" // To fetch screen size
#include "Graphics.h" // For everything -> resource creation, binding and drawing

// Needed for a helper function to load pre-compiled shader files
#pragma comment(lib, "d3dcompiler.lib")
#include <d3dcompiler.h>

#include "PathHelpers.h"



class BackgroundRipple
{
	const int rippleAttrNum = 5; // RGB of ripple , Intensity of ripple, Damping power on ripple

public:
	BackgroundRipple(float width, float height);
	void CreateGeometry();
	void LoadShaders();
	void LoadTextures();
	void SetDropColorIntensityDamping(float* arr);
	void LoadSampler();
	void Update(float deltaTime); // check for mouse press here
	void UpdateBuffers(); // run ripple algorithm here
	void Draw(float deltaTime);

private:
	float width, height;
	int frameX, frameY;
	bool mousePressed;

	// Holds ripple color, the initial intensity value, and damping. This variable is used by UpdateSubresource, which requires a pointer, so I created this on the heap for clarity and to prevent errors
	float* rippleAttr; 
	
	float timePassed;
	float frameLength = (1 / 60.0f);

	float* previousData;
	float* currentData;
	bool isCurrent;
	Ripple_VS_Data constData;
	Ripple_CalcPS_Data dampingConst;
	Ripple_DisplayPS_Data colorConst;
	
	Microsoft::WRL::ComPtr<ID3D11Texture2D> previous; 
	Microsoft::WRL::ComPtr<ID3D11Texture2D> current;
	
	
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> previousSRV;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> currentSRV;
	
	ID3D11UnorderedAccessView* uavList[3];
	ID3D11ShaderResourceView* unbindPS[1] = { nullptr };
	

	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> previousUAV;
	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> currentUAV;

	Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;

	

	Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
	Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;

	Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout;

	Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;

	ID3DBlob* vertexShaderBlob;
	ID3DBlob* pixelShaderBlob;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> displayPixelShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> calcPixelShader;
	

	std::wstring vertexShaderPath;
	std::wstring displayPixelShaderPath;
	std::wstring calcPixelShaderPath;

	int vertexCount, indexCount;
};

