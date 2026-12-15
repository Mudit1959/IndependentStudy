#include "GreekBox.h"


GreekBox::GreekBox(float wIn) 
{
	// -- SET PATHS --
	vertexPath = L"greekBoxVertex.cso";
	pixelPath = L"greekBoxPixel.cso";

	totalWidthR = TOTAL_WIDTH_TO_ANTA_RATIO;
	totalHeightR = totalWidthR * GOLDEN_RATIO;

	antaCapitalHeightR = CAPITAL_ANTA_HEIGHT_TO_WIDTH;
	meanderHeightR = antaCapitalHeightR * 0.8f;
	antaBaseHeightR = BASE_ANTA_HEIGHT_TO_WIDTH;
	pillarWidthR = PILLAR_WIDTH_TO_ANTA_RATIO;
	pillarHeightR = totalHeightR - antaCapitalHeightR - antaBaseHeightR;

	timePassed = 0;

	textboxOffset = DirectX::XMFLOAT2(100, 100);
	
	LoadShaders();
	
	SetScaling(wIn);
	CalcTextureMapOnePixel();
	CreateSB();
	SetConstants();
	
	CreateSampler();
	
}

void GreekBox::SetScaling(float wIn) 
{
	if (wIn < 11) { return; }
	
	antaWidth = wIn;
}

void GreekBox::SetOffset(float x, float y) 
{
	if (x < 0 || y < 0) { return; }

	textboxOffset = DirectX::XMFLOAT2(x, y);

}

void GreekBox::CalcTextureMapOnePixel()
{
	textureMapOnePixelSize.x = 1.0f / TEXTURE_MAP_RAW_SIZE_X;
	textureMapOnePixelSize.y = 1.0f / TEXTURE_MAP_RAW_SIZE_Y;
}

void GreekBox::CreateSB() 
{
	// -- STRUCTURED BUFFERS -- 
	
	// -- 1) ELEMENTS BUFFER -- 
	
	// For the elements themselves;
	// There are 9 objects to be displayed on screen in the following order
	// Background | Banners - 2 | Pillars - 2| Anta Capitals - 2 | Anta Bases - 2
	

	// -- PRELOAD DATA --
	preLoad = new greek_SB_Data[GREEK_SB_MAX_SIZE];
	//1) Draw Background first 
	// The background box does not strech the entire width and height - would result in blocked out color where nothing should be visible
	// Instead, imagine a box just overlapping by 2 pixels on all sides with other elements -> refer to diagram
	float bgWidthR = totalWidthR - (2 * antaWidthR);
	float bgHeightR = totalHeightR - meanderHeightR;
	preLoad[0].elementRatioSize = DirectX::XMFLOAT2(1.03f * bgWidthR, bgHeightR);
	preLoad[0].elementRatioOffset = DirectX::XMFLOAT2(antaWidthR - (0.015f * bgWidthR), meanderHeightR - (0.015f * bgHeightR));
	preLoad[0].styleTexIndex = DirectX::XMINT2(0, Background);
	preLoad[0].scrollFlip = DirectX::XMINT2(0, 0);

	loopCounter = 1;

	// 2) Draw Banners next 
	// The banners are scrolling banners. This is the only scrolling element for now, which means I can directly offset the UV too, based on time!
	// This was done by reordering the textures in the texture structured buffer, and in the physical arrays, then running a division of the textureIndex by 4 to yield 0 or 1. 
	// Since only banners have a texture index equal to 4, every other element's division will yield 0 and not affect the UV. 
	float yOffset;
	for(int i = 0; i<2; i++)
	{
		// This calibrates the y-offset such that one meander appeara at the top, while the other appears at the bottom
		yOffset = i;
		yOffset *= totalHeightR - meanderHeightR;
		
		preLoad[loopCounter].elementRatioSize = DirectX::XMFLOAT2(totalWidthR - (1.5f * antaWidthR), meanderHeightR);
		preLoad[loopCounter].elementRatioOffset = DirectX::XMFLOAT2(0.75f * antaWidthR, yOffset);
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, Banner);
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(1, 1 - (i*2)); // -(i*2) to change the direction of the UV offset
		loopCounter++;
	}

	// 3) Pillars
	// There are two pillars, one to the left, another to the right of the box.
	// The pillars share the same texture, the right one simply has its UV flipped
	// The pillars should be sized in the texture such that they have the same width as the anta capital and base. 
	// By setting the flip parameter of scroll flip to 1, I can display the same texture reflected about the y-axis
	float xOffset;
	yOffset = antaCapitalHeightR;

	for (int i = 0; i<2; i++) 
	{
		xOffset = antaWidthR - pillarWidthR; 
		xOffset += i * (totalWidthR - antaWidthR - 1 + pillarWidthR);

		preLoad[loopCounter].elementRatioSize = DirectX::XMFLOAT2( pillarWidthR, pillarHeightR + (0.01f * antaCapitalHeightR));
		preLoad[loopCounter].elementRatioOffset = DirectX::XMFLOAT2(xOffset,yOffset - (0.01f * antaCapitalHeightR));
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, PillarL + (i*1));
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(0, i);
		loopCounter++;
	}

	// 4) Capitals
	yOffset = 0;
	for (int i = 0; i < 2; i++) 
	{
		xOffset = i;
		xOffset *= totalWidthR - antaWidthR;
		preLoad[loopCounter].elementRatioSize = DirectX::XMFLOAT2(antaWidthR, antaCapitalHeightR);
		preLoad[loopCounter].elementRatioOffset = DirectX::XMFLOAT2(xOffset, yOffset);
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, Capital);
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(0, i);
		loopCounter++;
	}

	// 4) Bases
	yOffset = totalHeightR - antaBaseHeightR;
	for (int i = 0; i < 2; i++)
	{
		xOffset = i;
		xOffset *= totalWidthR - antaWidthR;
		preLoad[loopCounter].elementRatioSize = DirectX::XMFLOAT2(antaWidthR, antaBaseHeightR);
		preLoad[loopCounter].elementRatioOffset = DirectX::XMFLOAT2(xOffset, yOffset);
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, Base);
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(0, i);
		loopCounter++;
	}

	// -- SET ELEMENT DATA TO BUFFER --
	
	// MAJOR ERROR -> ElementWidth and ElementOffset are being set to extreme values that lie far outside the upper bounds... why?

	// Define the buffer to hold all these objects and information about them
	// This information will not be rewritten by the CPU ever! Thus, do not assign any CPUAccessFlags.
	D3D11_BUFFER_DESC elementSBDesc, textureSBDesc = {};
	elementSBDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	elementSBDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	elementSBDesc.ByteWidth = GREEK_SB_MAX_SIZE * sizeof(greek_SB_Data);
	elementSBDesc.StructureByteStride = sizeof(greek_SB_Data);
	elementSBDesc.CPUAccessFlags = 0;
	elementSBDesc.Usage = D3D11_USAGE_IMMUTABLE;

	// Use D3D11_SUBRESOURCE_DATA to point to the CPU-side data structure holding all memory to load into the buffer!
	D3D11_SUBRESOURCE_DATA elementData = {};
	elementData.pSysMem = preLoad;

	Graphics::Device->CreateBuffer(&elementSBDesc, &elementData, greek_Elements_SB.GetAddressOf());

	D3D11_SHADER_RESOURCE_VIEW_DESC elementSRVDesc, textureSRVDesc = {};
	elementSRVDesc.Format = DXGI_FORMAT_UNKNOWN; // Structured buffer has its own unique data size and organization.
	elementSRVDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER; // Treat this as a simple buffer of data
	elementSRVDesc.Buffer.NumElements = GREEK_SB_MAX_SIZE; // These are the maximum number of elements
	elementSRVDesc.Buffer.FirstElement = (unsigned int)0; // This was necessary here, but not elsewhere...

	HRESULT res = Graphics::Device->CreateShaderResourceView(greek_Elements_SB.Get(), &elementSRVDesc, greek_Elements_SB_SRV.GetAddressOf());

	// -----------------------------------------------------------------------------------------------------------

	// -- 2) TEXTURE DATA STORED IN STRUCTURED BUFFER -- 
	// 
	// -- REUSE sbDesc to create new buffer
	// The size of this buffer should be equal to the total no.of textures on the texture map. 
	// This is kept track of by the TEXTURE_SET_NUM & TEXTURE_SET_SIZE macros
	
	textureSBDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	textureSBDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	textureSBDesc.ByteWidth = sizeof(greek_Textures_SB_Data) * numTextures;
	textureSBDesc.StructureByteStride = sizeof(greek_Textures_SB_Data);
	textureSBDesc.CPUAccessFlags = 0;
	textureSBDesc.Usage = D3D11_USAGE_IMMUTABLE;

	// -- PRELOAD DATA -- 
	preLoadTextures = new greek_Textures_SB_Data[numTextures];

	for (int i = 0; i < numTextures; i++) 
	{
		preLoadTextures[i].textureScaledSize = DirectX::XMFLOAT2(texturesRawSizes[i * 2] * textureMapOnePixelSize.x, texturesRawSizes[(i * 2) + 1] * textureMapOnePixelSize.y);
		preLoadTextures[i].textureScaledOffset = DirectX::XMFLOAT2(texturesRawOffsets[i*2] * textureMapOnePixelSize.x, texturesRawOffsets[(i * 2) + 1] * textureMapOnePixelSize.y);
	}

	for (int i = 0; i < numTextures; i++) 
	{
		printf("Size X : %f | Size Y : %f | ", preLoadTextures[i].textureScaledSize.x, preLoadTextures[i].textureScaledSize.y);
		printf("Offset X : %f | Offset Y : %f\n", preLoadTextures[i].textureScaledOffset.x, preLoadTextures[i].textureScaledOffset.y);
	}
	
	D3D11_SUBRESOURCE_DATA textureData = {};
	textureData.pSysMem = preLoadTextures;

	Graphics::Device->CreateBuffer(&textureSBDesc, &textureData, greek_Textures_SB.GetAddressOf());

	textureSRVDesc.Format = DXGI_FORMAT_UNKNOWN; // Structured buffer has its own unique data size and organization.
	textureSRVDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	textureSRVDesc.Buffer.NumElements = numTextures;
	
	Graphics::Device->CreateShaderResourceView(greek_Textures_SB.Get(), &textureSRVDesc, greek_Textures_SB_SRV.GetAddressOf());

	DirectX::CreateWICTextureFromFile(Graphics::Device.Get(), Graphics::Context.Get(), FixPath(L"../../Assets/TextureMap.png").c_str(), nullptr, textureMapSRV.GetAddressOf());
}

void GreekBox::SetConstants() 
{
	// -- Create constant buffer for the vertex shader -- 
	
	// Remember constant buffers are being written to every frame, so they must be editable by the CPU
	// The screen size, the size of the anta (which sets the size for everything else), and the position of the text-box can change at any given moment.
	// This is why they're being written to every frame. 
	// The constant buffer will be written to using memcpy and Map(), which locks the GPU subresource for writing from the CPU

	vertexConstants.antaWidth = antaWidth;
	vertexConstants.textboxOffset = textboxOffset;
	vertexConstants.textureSetSize = TEXTURE_SET_SIZE;

}

void GreekBox::LoadShaders() 
{
	

	// -- LOAD VERTEX SHADER -- 
	ID3DBlob* vertexBlob;
	D3DReadFileToBlob(FixPath(vertexPath).c_str(), &vertexBlob);
	Graphics::Device->CreateVertexShader(
		vertexBlob->GetBufferPointer(),
		vertexBlob->GetBufferSize(), 
		0, 
		vertexShader.GetAddressOf());

	// -- LOAD PIXEL SHADER -- 
	ID3DBlob* pixelBlob;
	D3DReadFileToBlob(FixPath(pixelPath).c_str(), &pixelBlob);
	Graphics::Device->CreatePixelShader(
		pixelBlob->GetBufferPointer(),
		pixelBlob->GetBufferSize(),
		0,
		pixelShader.GetAddressOf());
}

void GreekBox::CreateSampler()
{
	// -- CREATE SAMPLER --

	// Define sampler description
	D3D11_SAMPLER_DESC samplerDesc = {};
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_MIRROR;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_MIRROR;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_MIRROR;
	
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT; // I want smooth interpolation, and am not concerned about sharpness/noise
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	// Then use Device for creation on the GPU
	Graphics::Device->CreateSamplerState(&samplerDesc, samplerState.GetAddressOf());
}

void GreekBox::Draw() 
{
	// -- SET TOPOLOGY -- 
	Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// No vertex or index buffers

	// -- SET SHADERS & RESOURCES -- 
	Graphics::Context->VSSetShader(vertexShader.Get(), 0, 0);
	Graphics::Context->PSSetShader(pixelShader.Get(), 0, 0);

	SetConstants();

	Graphics::Context->VSSetShaderResources(0, 1, greek_Elements_SB_SRV.GetAddressOf());
	Graphics::FillAndBindNextConstantBuffer(&vertexConstants, sizeof(greek_VS_CB_Data), D3D11_VERTEX_SHADER, 0);

	
	Graphics::Context->PSSetShaderResources(0, 1, greek_Textures_SB_SRV.GetAddressOf());
	Graphics::Context->PSSetShaderResources(1, 1, textureMapSRV.GetAddressOf());
	Graphics::Context->PSSetSamplers(0, 1, samplerState.GetAddressOf());
	pixelConstants.time = timePassed;
	Graphics::FillAndBindNextConstantBuffer(&pixelConstants, sizeof(greek_PS_CB_Data), D3D11_PIXEL_SHADER, 0);

	// -- DRAW --
	Graphics::Context->DrawInstanced(4, GREEK_SB_MAX_SIZE, 0, 0);

	// -- UNBIND SAMPLERS AND RESOURCES -- 
	ID3D11ShaderResourceView* nullSRV[3] = {nullptr, nullptr, nullptr};
	Graphics::Context->VSSetShaderResources(0, 1, nullSRV);
	Graphics::Context->PSSetShaderResources(0, 2, nullSRV);
	ID3D11SamplerState* nullSampler[1] = { nullptr };
	Graphics::Context->PSSetSamplers(0, 1, nullSampler);

	// -- RESET TOPOLOGY -- 
	Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

}

void GreekBox::Update(float deltaTime) 
{
	timePassed+=deltaTime * 0.1;

	vertexConstants.screenOnePixelSize = DirectX::XMFLOAT2(2.0f / Window::Width(), 2.0f / Window::Height());
}

GreekBox::~GreekBox()
{
	delete[] preLoad;
	delete[] preLoadTextures;
}