#include "GreekTextBox.h"


GreekTextBox::GreekTextBox(float wIn) 
{
	SetScaling(wIn);
	CreateSB();
}

void GreekTextBox::SetScaling(float wIn) 
{
	if (wIn < 11) { return; }
	
	antaWidth = wIn;
	
	
	totalWidth = TOTAL_WIDTH_TO_ANTA_RATIO * wIn;
	totalHeight = totalWidth * GOLDEN_RATIO;

	antaCapitalHeight = CAPITAL_ANTA_HEIGHT_TO_WIDTH * antaWidth;
	meanderHeight = antaCapitalHeight;
	
	antaBaseHeight = BASE_ANTA_HEIGHT_TO_WIDTH * antaWidth;
	pillarHeight = totalHeight - antaCapitalHeight - antaBaseHeight;

}

void GreekTextBox::CreateSB() 
{
	D3D11_BUFFER_DESC sbDesc;
	sbDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	sbDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	sbDesc.ByteWidth = sizeof(greek_SB_Data) * GREEK_SB_MAX_SIZE;
	sbDesc.StructureByteStride = sizeof(greek_SB_Data);
	sbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	sbDesc.Usage = D3D11_USAGE_DYNAMIC;

	textureDataCount = TEXTURE_SET_SIZE * TEXTURE_SET_NUM;
	for (int i = 0; i < textureDataCount; i++) 
	{
		texElementsRawOffsets[i] = i * 11;
	}

	preLoad = new greek_SB_Data[8];
	
	Graphics::Device->CreateBuffer(&sbDesc, 0, greekSB.GetAddressOf());



	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = DXGI_FORMAT_UNKNOWN; // Structured buffer has its own unique data size and organization.
	srvDesc.ViewDimension = D3D10_1_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.NumElements = GREEK_SB_MAX_SIZE;

	Graphics::Device->CreateShaderResourceView(greekSB.Get(), &srvDesc, greekSB_SRV.GetAddressOf());

	HRESULT res = CreateWICTextureFromFile(Graphics::Device.Get(), Graphics::Context.Get(), FixPath(L"../../Assets/VisualDebug.png").c_str(), nullptr, textureMapSRV.GetAddressOf());
}

GreekTextBox::~GreekTextBox()
{
	delete[] preLoad;
}