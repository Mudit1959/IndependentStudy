#include "LineOfText.h"

using namespace DirectX; // Need to use this to effectively use CreateWICTextureFromFile

LineOfText::LineOfText(float x, float y) 
{
	cbData.wholeOffset = DirectX::XMFLOAT2(x, y);
	timePassed = 0;

	vsPath = L"glyphVertex.cso";
	psPath = L"glyphPixel.cso";
	
	CreateStructuredBuffer();

	LoadShaders();
	LoadSampler();

	// -- LOAD TEXTURE --
	HRESULT res = CreateWICTextureFromFile(Graphics::Device.Get(), Graphics::Context.Get(), FixPath(L"../../Assets/HinaMincho-Regular.png").c_str(), nullptr, atlasSRV.GetAddressOf());
	
}



void LineOfText::CreateStructuredBuffer() 
{
	// -- CREATE STRUCTURED BUFFER --
	
	// Not handling dynamic text values yet
	// Creating the buffer with preloaded data

	// Start off with the buffer description
	D3D11_BUFFER_DESC sbDesc = {}; 
	sbDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE; // Structured buffers are treated as shader resources, meaning they use t registers in the shader
	sbDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED; // Structured buffers are specified in the miscellaneous flag, not the bind flag!
	sbDesc.Usage = D3D11_USAGE_IMMUTABLE; // The data of the buffer will be edited
	sbDesc.CPUAccessFlags = 0; // The CPU should not be able to access this data
	sbDesc.ByteWidth = MAX_SB_SIZE * sizeof(sbData); // The buffer is as big as can be -> maximum of 4096 characters on screen
	sbDesc.StructureByteStride = sizeof(sbData); // MUST SPECIFY THE STRIDE SINCE IT IS A STUCTURED BUFFER

	// Set initial data -> data for each character in the string
	if (glyphInfo == NULL) 
	{
		glyphInfo = new sbData[MAX_SB_SIZE];
		glyphCount = 0;
		const char* text = TEST_TEXT;
		while (*text != '\0') // while the pointer's data is NOT the end of the string
		{
			// A -> 65
			// a -> 97
			// fetch the integer value of the character and use that to calculate the UV coordinate
			
			glyphInfo[glyphCount].atlasValue = int(*text);
			glyphInfo[glyphCount].kerning = 0; // No kerning for now
			glyphCount++;
			text++; // Move to next character
		}
	}
	for (int i = 0; i < glyphCount; i++) 
	{
		printf("%c | %d\n", (char)glyphInfo[i].atlasValue, glyphInfo[i].atlasValue);
	}
	// copy glyph data to buffer during its creation 
	D3D11_SUBRESOURCE_DATA initialData = {};
	initialData.pSysMem = glyphInfo; // point to the array of glyph data on the CPU-side
	// No need to set any pitch as all data is in one row

	Graphics::Device->CreateBuffer(&sbDesc, &initialData, glyphSB.GetAddressOf());

	// To use the buffer, we need to be able to access it from the shader. 
	// Thus, we need an SRV / shader resource view
	
	// -- CREATE SRV --
	
	// start with SRV desc
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN; // This buffer does not follow any typical texture format, since it is not a texture. The format is left as unknown.
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER; // This is simply a buffer of data
	srvDesc.Buffer.NumElements = MAX_SB_SIZE; // With buffers you need to specify the number of elements within the buffer

	Graphics::Device->CreateShaderResourceView(glyphSB.Get(), &srvDesc, glyphSB_SRV.GetAddressOf());
}

void LineOfText::LoadShaders()
{
	// -- READ Compiled Shader Object (cso) files into a Binary Large OBject (BLOB) -- 
	D3DReadFileToBlob(FixPath(vsPath).c_str(), &vertexBlob);
	D3DReadFileToBlob(FixPath(psPath).c_str(), &pixelBlob);

	// -- USE BLOBs to create vertex and pixel shaders -- 
	Graphics::Device->CreateVertexShader(vertexBlob->GetBufferPointer(), vertexBlob->GetBufferSize(), nullptr, vertexShader.GetAddressOf());
	Graphics::Device->CreatePixelShader(pixelBlob->GetBufferPointer(), pixelBlob->GetBufferSize(), nullptr, pixelShader.GetAddressOf());


}

LineOfText::~LineOfText() 
{
	delete[] glyphInfo;
	glyphInfo = nullptr;
}

void LineOfText::LoadSampler()
{
	// -- CREATE SAMPLER --
	
	// Define sampler description
	D3D11_SAMPLER_DESC samplerDesc = {};
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.BorderColor[3] = 0.0f; // Setting alpha of the border color to 0
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; // I do not want a pixelated effect for this font. 
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	// Then use Device for creation on the GPU
	Graphics::Device->CreateSamplerState(&samplerDesc, samplerState.GetAddressOf());
}


void LineOfText::Draw() 
{
	// -- SET PRIMITIVE TOPOLOGY -- 
	// In this case, we are using instance draw calls, coupled with no vertex or index buffers
	// With each instance, we will provide 4 vertices, with the vertex IDs 0,1,2,3
	// Thus, the topology must change -> Which topology can be used to render a strip of triangles?

	Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// -- NO NEED TO SET VERTEX BUFFER, INDEX BUFFER, OR INPUT LAYOUT --

	// -- SET SHADERS -- 
	Graphics::Context->VSSetShader(vertexShader.Get(), 0, 0);
	Graphics::Context->PSSetShader(pixelShader.Get(), 0, 0);


	// -- SET SHADER RESOURCES --
	// Vertex shader will need access to the list of glyphs
	Graphics::Context->VSSetShaderResources(0, 1, glyphSB_SRV.GetAddressOf());
	// And will need access to constant data shared amongst all vertices.
	cbData.widthToHeightRatio = ATLAS_CELL_PIXEL_WIDTH / ATLAS_CELL_PIXEL_HEIGHT;
	cbData.lineHeight = 50;
	cbData.jumpUV = DirectX::XMFLOAT2(ATLAS_CELL_PIXEL_WIDTH / ATLAS_WIDTH, 1.0f);
	cbData.onePixelSize.x = 2.0f / Window::Width();
	cbData.onePixelSize.y = 2.0f / Window::Height();
	
	Graphics::FillAndBindNextConstantBuffer(&cbData, sizeof(glyph_VS_Constants), D3D11_VERTEX_SHADER, 0);

	// Pixel Shader will need access to the sampler and the atlas texture
	Graphics::Context->PSSetSamplers(0, 1, samplerState.GetAddressOf());
	Graphics::Context->PSSetShaderResources(0, 1, atlasSRV.GetAddressOf());


	// -- DRAW INSTANCED --
	Graphics::Context->DrawInstanced(4, glyphCount, 0, 0);

	// -- UNBIND ANY SHADER RESOURCES --
	ID3D11SamplerState* null[1] = { nullptr };
	Graphics::Context->PSSetSamplers(0, 1, null);
	ID3D11ShaderResourceView* nullSRV[3] = { nullptr, nullptr, nullptr};
	Graphics::Context->PSSetShaderResources(0, 1, nullSRV);
	Graphics::Context->VSSetShaderResources(0, 1, nullSRV);

	// -- RESET TOPOLOGY TO TRIANGLE LIST
	Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}
