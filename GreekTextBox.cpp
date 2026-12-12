#include "GreekTextBox.h"

GreekTextBox::GreekTextBox(float wIn) 
{
	totalWidthR = TOTAL_WIDTH_TO_ANTA_RATIO;
	totalHeightR = totalWidthR * GOLDEN_RATIO;

	antaCapitalHeightR = CAPITAL_ANTA_HEIGHT_TO_WIDTH;
	meanderHeightR = antaCapitalHeightR * 0.8f;
	antaBaseHeightR = BASE_ANTA_HEIGHT_TO_WIDTH;
	
	pillarHeightR = totalHeightR - antaCapitalHeightR - antaBaseHeightR;

	

	textboxOffset = DirectX::XMFLOAT2(100, 100);

	SetScaling(wIn);
	CreateSB();
	CreateSampler();
}

void GreekTextBox::SetScaling(float wIn) 
{
	if (wIn < 11) { return; }
	
	antaWidth = wIn;
}

void GreekTextBox::SetOffset(float x, float y) 
{
	if (x < 0 || y < 0) { return; }

	textboxOffset = DirectX::XMFLOAT2(x, y);

}

void GreekTextBox::CreateSB() 
{
	// -- STRUCTURED BUFFERS -- 
	
	// -- 1) ELEMENTS BUFFER -- 
	
	// For the elements themselves;
	// There are 9 objects to be displayed on screen in the following order
	// Background | Banners - 2 | Pillars - 2| Anta Capitals - 2 | Anta Bases - 2
	// Define the buffer to hold all these objects and information about them
	// This information will not be rewritten by the CPU ever! Thus, do not assign any CPUAccessFlags.
	D3D11_BUFFER_DESC sbDesc;
	sbDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	sbDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	sbDesc.ByteWidth = sizeof(greek_SB_Data) * GREEK_SB_MAX_SIZE;
	sbDesc.StructureByteStride = sizeof(greek_SB_Data);
	sbDesc.CPUAccessFlags = 0;
	sbDesc.Usage = D3D11_USAGE_DEFAULT;

	// -- PRELOAD DATA --
	preLoad = new greek_SB_Data[GREEK_SB_MAX_SIZE];
	//1) Draw Background first 
	// The background box does not strech the entire width and height - would result in blocked out color where nothing should be visible
	// Instead, imagine a box just overlapping by 2 pixels on all sides with other elements -> refer to diagram
	preLoad[0].elementLocalRatioSize = DirectX::XMFLOAT2(totalWidthR - (1.5f * antaWidthR), pillarHeightR + (0.5f * antaCapitalHeightR) + (0.5f * antaBaseHeightR));
	preLoad[0].elementLocalPixelSizeAdd = DirectX::XMFLOAT2(0, 0); // 4 pixels should be added to the size
	preLoad[0].elementLocalRatioOffset = DirectX::XMFLOAT2(antaWidthR * 0.75f, antaCapitalHeightR/2.0f);
	preLoad[0].elementLocalPixelOffset = DirectX::XMFLOAT2(0,0); // offset it back to overlap by 2 pixels each way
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
		
		preLoad[loopCounter].elementLocalRatioSize = DirectX::XMFLOAT2(totalWidthR - (1.5f * antaWidthR), meanderHeightR);
		preLoad[loopCounter].elementLocalPixelSizeAdd = DirectX::XMFLOAT2(0, 0);
		preLoad[loopCounter].elementLocalRatioOffset = DirectX::XMFLOAT2(0.75f * antaWidthR, yOffset);
		preLoad[loopCounter].elementLocalPixelOffset = DirectX::XMFLOAT2(0, 0);
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, Banner);
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(1 - (i*2), 0); // -(i*2) to change the direction of the UV offset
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
		xOffset = i; 
		xOffset *= totalWidthR - antaWidthR;
		preLoad[loopCounter].elementLocalRatioSize = DirectX::XMFLOAT2(antaWidthR, pillarHeightR);
		preLoad[loopCounter].elementLocalPixelSizeAdd = DirectX::XMFLOAT2(0, 4);
		preLoad[loopCounter].elementLocalRatioOffset = DirectX::XMFLOAT2(xOffset,yOffset);
		preLoad[loopCounter].elementLocalPixelOffset = DirectX::XMFLOAT2(0, -2);
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, Pillar);
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(0, i);
		loopCounter++;
	}

	// 4) Capitals
	yOffset = 0;
	for (int i = 0; i < 2; i++) 
	{
		xOffset = i;
		xOffset *= totalWidthR - antaWidthR;
		preLoad[loopCounter].elementLocalRatioSize = DirectX::XMFLOAT2(antaWidthR, antaCapitalHeightR);
		preLoad[loopCounter].elementLocalPixelSizeAdd = DirectX::XMFLOAT2(0, 0);
		preLoad[loopCounter].elementLocalRatioOffset = DirectX::XMFLOAT2(xOffset, yOffset);
		preLoad[loopCounter].elementLocalPixelOffset = DirectX::XMFLOAT2(0, 0);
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
		preLoad[loopCounter].elementLocalRatioSize = DirectX::XMFLOAT2(antaWidthR, antaBaseHeightR);
		preLoad[loopCounter].elementLocalPixelSizeAdd = DirectX::XMFLOAT2(0, 0);
		preLoad[loopCounter].elementLocalRatioOffset = DirectX::XMFLOAT2(xOffset, yOffset);
		preLoad[loopCounter].elementLocalPixelOffset = DirectX::XMFLOAT2(0, 0);
		preLoad[loopCounter].styleTexIndex = DirectX::XMINT2(0, Base);
		preLoad[loopCounter].scrollFlip = DirectX::XMINT2(0, i);
		loopCounter++;
	}

	// -- SET ELEMENT DATA TO BUFFER --
	
	// Use D3D11_SUBRESOURCE_DATA to point to the CPU-side data structure holding all memory to load into the buffer!
	D3D11_SUBRESOURCE_DATA initialData = {};
	initialData.pSysMem = preLoad;

	Graphics::Device->CreateBuffer(&sbDesc, &initialData, greek_Elements_SB.GetAddressOf());

	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = DXGI_FORMAT_UNKNOWN; // Structured buffer has its own unique data size and organization.
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.NumElements = GREEK_SB_MAX_SIZE;

	Graphics::Device->CreateShaderResourceView(greek_Elements_SB.Get(), &srvDesc, greek_Elements_SB_SRV.GetAddressOf());

	// -----------------------------------------------------------------------------------------------------------

	// -- 2) TEXTURE DATA STORED IN STRUCTURED BUFFER -- 
	// 
	// -- REUSE sbDesc to create new buffer
	// The size of this buffer should be equal to the total no.of textures on the texture map. 
	// This is kept track of by the TEXTURE_SET_NUM & TEXTURE_SET_SIZE macros
	
	sbDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	sbDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	sbDesc.ByteWidth = sizeof(greek_Textures_SB_Data) * numTextures;
	sbDesc.StructureByteStride = sizeof(greek_Textures_SB_Data);
	sbDesc.CPUAccessFlags = 0;
	sbDesc.Usage = D3D11_USAGE_DEFAULT;

	// -- PRELOAD DATA -- 
	preLoadTextures = new greek_Textures_SB_Data[numTextures];

	for (int i = 0; i < numTextures; i++) 
	{
		preLoadTextures[i].textureRawSize = DirectX::XMFLOAT2(texturesRawSizes[i * 2], texturesRawSizes[(i * 2) + 1]);
		preLoadTextures[i].textureRawOffset = DirectX::XMFLOAT2(0, texturesRawOffsets[i]);
	}
	
	initialData = {};
	initialData.pSysMem = preLoadTextures;

	Graphics::Device->CreateBuffer(&sbDesc, &initialData, greek_Textures_SB.GetAddressOf());
	srvDesc.Buffer.NumElements = numTextures;
	Graphics::Device->CreateShaderResourceView(greek_Textures_SB.Get(), &srvDesc, greek_Elements_SB_SRV.GetAddressOf());

	HRESULT res = DirectX::CreateWICTextureFromFile(Graphics::Device.Get(), Graphics::Context.Get(), FixPath(L"../../Assets/VisualDebug.png").c_str(), nullptr, textureMapSRV.GetAddressOf());
}

void GreekTextBox::CreateSampler()
{
	// -- CREATE SAMPLER --

	// Define sampler description
	D3D11_SAMPLER_DESC samplerDesc = {};
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.BorderColor[3] = 0.0f; // Setting alpha of the border color to 0
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; // I want smooth interpolation, and am not concerned about sharpness/noise
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	// Then use Device for creation on the GPU
	Graphics::Device->CreateSamplerState(&samplerDesc, samplerState.GetAddressOf());
}

GreekTextBox::~GreekTextBox()
{
	delete[] preLoad;
	delete[] preLoadTextures;
}