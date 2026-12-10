#include "Box.h"


using namespace DirectX;

const float PI = 3.14159265f;



Box::Box() 
{
	vertexCount = 4; // Every box is made of 4 vertices
	indexCount = 6; 
	SetKind(); // By default, the box 
	pixelShaderPath = L"PixelShader.cso"; // Path to Pixel Shader
	vertexShaderPath = L"boxVertexShader.cso"; // Path to Vertex Shader
	circlePSPath = L"circlePixelShader.cso"; // Path to circle shader
	smoothLinePSPath = L"smoothLinePixelShader.cso"; // Path to smooth line shader
	cornerPSPath = L"cornerOPixelShader.cso";
	CreateGeometry();
	LoadShaders();

}

void Box::SetKind(Kind k)
{
	kind = k;
}

void Box::SetWidthHeight(float x, float y) 
{
	if (x < 0 || y < 0) { return; }
	data.boxSize = DirectX::XMFLOAT2(x, y);	
}

void Box::SetXY(float x, float y)
{
	if (x < 0 || y < 0) { return; }
	data.offset = DirectX::XMFLOAT2(x, y);
}

void Box::SetOpacity(float opacity)
{
	if (opacity < 0) { return; }
	data.opacity = opacity;
}

void Box::SetColor(float r, float g, float b) 
{
	data.color = DirectX::XMFLOAT3(r, g, b);
}

void Box::SetAngle(float a) 
{
	data.angle = a;
}

void Box::SetInvSmoothIntensity(float i)
{
	if (i < 0) { return; }
	data.inverseSmoothIntensity = i;
}

void Box::FlipXYAndBind(bool flipX, bool flipY)
{
	cornerOData.flipX = flipX ? 1 : 0;
	cornerOData.flipY = flipY ? 1 : 0;

	data.offset.x = flipX ? Window::Width() - (inset.x) - data.boxSize.x : (inset.x);
	data.offset.y = flipY ? Window::Height() - (inset.y) - data.boxSize.y : (inset.y);

	Graphics::FillAndBindNextConstantBuffer(&data, sizeof(Box_VS_Data), D3D11_VERTEX_SHADER, 0);
	Graphics::FillAndBindNextConstantBuffer(&cornerOData, sizeof(CornerO_PS_Data), D3D11_PIXEL_SHADER, 0);
	
}

void Box::CreateGeometry()
{

	// -- COLORS -- 
	// defining colors for ease of use. 
	XMFLOAT4 red = XMFLOAT4(1.0f, 0.0f, 0.0f, 1.0f);
	XMFLOAT4 green = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);
	XMFLOAT4 blue = XMFLOAT4(0.0f, 0.0f, 1.0f, 1.0f);

	// -- VERTEX ARRAY --
	// Holds all the vertices necessary to display a quad. 
	// The vertex coordinates are known as "normalized device coordinates" or "homogenous screen coordinates". 
	// These coordinates represent a position in space on the screen, relative to the screen resolution
	// Rescaling the screen would rescale the quad being rendered too. 
	Vertex vertices[] =
	{
		{ XMFLOAT3(0.0f, 0.0f, +0.0f), XMFLOAT2(0, 0)},
		{ XMFLOAT3(+1.0f, 0.0f, +0.0f), XMFLOAT2(1, 0) },
		{ XMFLOAT3(+1.0f, -1.0f, +0.0f), XMFLOAT2(1, 1) },
		{ XMFLOAT3(0.0f, -1.0f, +0.0f), XMFLOAT2(0, 1)}
	};

	// -- INDICES ARRAY --
	// The order in which to render vertices on-screen (clockwise)
	// Every quad is made up of 2 triangles
	// So we feed in 6 indices -> 3 each to define the triangles. 
	// An indices array saves memory when rendering millions of quads. 
	unsigned int indices[] = { 0, 1, 2, 0, 2, 3 };

	// -- CONSTANTS --
	data.boxSize = DirectX::XMFLOAT2(0, 0);
	data.offset = DirectX::XMFLOAT2(0, 0);
	data.opacity = 0.2f;
	data.angle = 0;
	
	
	// -- GRAPHICS -- 
	{// 
	// Graphics Device -> Used to CREATE AND DEFINE resources and API state objects. 
	// Resources are sets of rendering data stored on the GPU for drawing each object. 
	// API State objects define the manner objects should be drawn (rendering options). 
	// 
	// Graphics Device Context -> Used to SET AND DECOUPLE resources, and API state objects. Issues all rendering commands.
	// 
	// Swap Chain -> Function for presenting the final pixels on screen.
	}

	// -- RESOURCE CREATION --
	// 1) Define the kind of memory buffer you need.
	// 2) Optionally initialize it with some pre-defined data.
	// 3) Ask the API to create it. 

	// .Get vs .GetAddressOf
	{
		// For ComPtrs, 
		// .Get() returns the raw underlying C++ pointer
		// However, for storing the object created by the D3D API, we need the address of the C++ pointer!
		// .GetAddressOf() returns the address of the C++ pointer. 
	}

	// -- VERTEX BUFFER --
	{
		// 1) Defining the vertex buffer characteristics
		D3D11_BUFFER_DESC vbd = {};
		vbd.Usage = D3D11_USAGE_IMMUTABLE; // We will never try to change data during runtime
		vbd.ByteWidth = sizeof(Vertex) * vertexCount;  // How big is the buffer?
		vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER; // What kind of buffer should it be treated as at runtime? (when binded!)
		vbd.CPUAccessFlags = 0;	// Can the CPU access this data during run-time (NO! = 0)
		vbd.MiscFlags = 0; 
		vbd.StructureByteStride = 0; 

		// 2) Providing pre-set vertex data
		D3D11_SUBRESOURCE_DATA initialVertexData = {}; // via a struct that points to the data on system memory 
		initialVertexData.pSysMem = vertices; // pSysMem -> Pointer to system memory

		// 3) Create the buffer
		
		//  For debugging, "almost all methods return an HRESULT"
		// Check if the HRESULT was S_OK, if not you can print the debug logs/error message
		//

		Graphics::Device->CreateBuffer(&vbd, &initialVertexData, vertexBuffer.GetAddressOf());
	}

	// -- INDEX BUFFER --
	{
		// 1) Defining the need for an index buffer 
		D3D11_BUFFER_DESC ibd = {};
		ibd.Usage = D3D11_USAGE_IMMUTABLE;	// Will not change data during runtime
		ibd.ByteWidth = sizeof(unsigned int) * indexCount;	// Size of the index array (how many indices? * size of each index)
		ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;	// What kind of buffer should it be treated as at runtime? (when binded!)
		ibd.CPUAccessFlags = 0;	// CPU should not be able to access the data (0)
		ibd.MiscFlags = 0;
		ibd.StructureByteStride = 0; // Should I skip some initial block of data?

		// 2) Optionally loading it with pre-defined indices order
		D3D11_SUBRESOURCE_DATA initialIndexData = {}; 
		initialIndexData.pSysMem = indices; // pSysMem -> pointer to System Memory

		// 3) Asking the GPU to create this resource via the API. 
		Graphics::Device->CreateBuffer(&ibd, &initialIndexData, indexBuffer.GetAddressOf());
	}

	// -- OLD CONSTANT BUFFER WITHOUT RING BUFFER--
	{ /*
		D3D11_BUFFER_DESC cbd = {};
		cbd.Usage = D3D11_USAGE_DYNAMIC;
		cbd.ByteWidth = ((sizeof(BoxData) + 15) / 16) * 16;
		cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		Graphics::Device->CreateBuffer(&cbd, 0, constantBuffer.GetAddressOf());
		*/
	}
	

	// -- SMOOTH LINE --
	{
		// For a smooth line, I want to anchor the line on the midpoint of the left vertical edge of the box for rotation, offset. 
		// Done by rendering three triangles instead of two, using the four corners and the anchor point as my vertices. 

		smoothVertCount = 5;
		smoothIndexCount = 9;

		// -- VERTEX ARRAY --
		// Holds all the vertices necessary to display a quad. 
		// The vertex coordinates are known as "normalized device coordinates" or "homogenous screen coordinates". 
		// These coordinates represent a position in space on the screen, relative to the screen resolution
		// Rescaling the screen would rescale the quad being rendered too. 
			Vertex smoothVertices[] =
			{
				{ XMFLOAT3(0.0f, 0.0f, +0.0f), XMFLOAT2(0, 0.5)},
				{ XMFLOAT3(0.0f, +0.5f, +0.0f), XMFLOAT2(0, 0) },
				{ XMFLOAT3(+1.0f, +0.5f, +0.0f), XMFLOAT2(1, 0) },
				{ XMFLOAT3(+1.0f, -0.5f, +0.0f), XMFLOAT2(1, 1)},
				{ XMFLOAT3(+0.0f, -0.5f, +0.0f), XMFLOAT2(0, 1)},
			};

			// -- INDICES ARRAY --
			// The order in which to render vertices on-screen (clockwise)
			// Every quad is made up of 2 triangles
			// So we feed in 6 indices -> 3 each to define the triangles. 
			// An indices array saves memory when rendering millions of quads. 
			unsigned int smoothIndices[] = { 0, 1, 2, 0, 2, 3, 0, 3, 4};

			// -- RESOURCE CREATION --
			// 1) Define the kind of memory buffer you need.
			// 2) Optionally initialize it with some pre-defined data.
			// 3) Ask the API to create it. 

			// -- VERTEX BUFFER --
			{
				// 1) Defining the vertex buffer characteristics
				D3D11_BUFFER_DESC vbd = {};
				vbd.Usage = D3D11_USAGE_IMMUTABLE; // We will never try to change data during runtime
				vbd.ByteWidth = sizeof(Vertex) * smoothVertCount;  // How big is the buffer?
				vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER; // What kind of buffer should it be treated as at runtime? (when binded!)
				vbd.CPUAccessFlags = 0;	// Can the CPU access this data during run-time (NO! = 0)
				vbd.MiscFlags = 0;
				vbd.StructureByteStride = 0;

				// 2) Providing pre-set vertex data
				D3D11_SUBRESOURCE_DATA initialVertexData = {}; // via a struct that points to the data on system memory 
				initialVertexData.pSysMem = smoothVertices; // pSysMem -> Pointer to system memory

				// 3) Create the buffer

				//  For debugging, "almost all methods return an HRESULT"
				// Check if the HRESULT was S_OK, if not you can print the debug logs/error message
				//

				Graphics::Device->CreateBuffer(&vbd, &initialVertexData, smoothLineVertexBuffer.GetAddressOf());
			}

			// -- INDEX BUFFER --
			{
				// 1) Defining the need for an index buffer 
				D3D11_BUFFER_DESC ibd = {};
				ibd.Usage = D3D11_USAGE_IMMUTABLE;	// Will not change data during runtime
				ibd.ByteWidth = sizeof(unsigned int) * smoothIndexCount;	// Size of the index array (how many indices? * size of each index)
				ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;	// What kind of buffer should it be treated as at runtime? (when binded!)
				ibd.CPUAccessFlags = 0;	// CPU should not be able to access the data (0)
				ibd.MiscFlags = 0;
				ibd.StructureByteStride = 0; // Should I skip some initial block of data?

				// 2) Optionally loading it with pre-defined indices order
				D3D11_SUBRESOURCE_DATA initialIndexData = {};
				initialIndexData.pSysMem = smoothIndices; // pSysMem -> pointer to System Memory

				// 3) Asking the GPU to create this resource via the API. 
				Graphics::Device->CreateBuffer(&ibd, &initialIndexData, smoothLineIndexBuffer.GetAddressOf());
			}
	}

}

void Box::LoadShaders() 
{
	// -- SHADERS --
	{
		// Shaders are not typical resources. 
		// They need to be precompiled. This is done by including <d3dcompiler.h>
		// They do not require a resource description, but they do need a BLOB.
		
		// Every shader is first read into a Binary Large OBject (BLOB)
		// Essentially, a big chunk of data. 
		D3DReadFileToBlob(FixPath(pixelShaderPath).c_str(), &pixelShaderBlob);
		D3DReadFileToBlob(FixPath(vertexShaderPath).c_str(), &vertexShaderBlob);

		// -- The shaders are being created on the GPU, so the address to be provided is fetched through GetAddressOf(), not Get()!
		Graphics::Device->CreatePixelShader(
			pixelShaderBlob->GetBufferPointer(), // Where is the blob located?	
			pixelShaderBlob->GetBufferSize(),	// How big is the blob?
			0,										
			pixelShader.GetAddressOf());		// Where should the D3D11 object be linked once created?

		Graphics::Device->CreateVertexShader(
			vertexShaderBlob->GetBufferPointer(),	// Where is the blob located?
			vertexShaderBlob->GetBufferSize(),		// How big is the blob?
			0,										
			vertexShader.GetAddressOf());			// Where should the D3D11 object be linked once created?

		// The vertex shader blob MUST NOT BE EDITED before creating the necessary input layout. 
		// I can reuse the pixel shader blob to create more pixel shaders. 

		// ----- Smooth Line Pixel Shader ------
		D3DReadFileToBlob(FixPath(smoothLinePSPath).c_str(), &pixelShaderBlob);
		Graphics::Device->CreatePixelShader(
			pixelShaderBlob->GetBufferPointer(), // Where is the blob located?	
			pixelShaderBlob->GetBufferSize(),	// How big is the blob?
			0,
			smoothLinePixelShader.GetAddressOf());	// Where should the D3D11 object be linked once created?

		// ----- Circle Pixel Shader ------
		D3DReadFileToBlob(FixPath(circlePSPath).c_str(), &pixelShaderBlob);
		Graphics::Device->CreatePixelShader(
			pixelShaderBlob->GetBufferPointer(), // Where is the blob located?	
			pixelShaderBlob->GetBufferSize(),	// How big is the blob?
			0,
			circlePixelShader.GetAddressOf());	// Where should the D3D11 object be linked once created?

		// ----- Frame Pixel Shader ------
		D3DReadFileToBlob(FixPath(cornerPSPath).c_str(), &pixelShaderBlob);
		Graphics::Device->CreatePixelShader(
			pixelShaderBlob->GetBufferPointer(), // Where is the blob located?	
			pixelShaderBlob->GetBufferSize(),	// How big is the blob?
			0,
			cornerPixelShader.GetAddressOf());	// Where should the D3D11 object be linked once created?



	}

	// -- INPUT LAYOUT --
	{
		// Input Layouts describe the way vertices should be fed into the Vertex Shader. 
		// Crucial to get right. 
		// The rest of the pieline breaks if the input layout does not match the vertex struct in the vertex shader.
		//
		const int inputNums = 2;
		// For each data member in a vertex, create a description
		D3D11_INPUT_ELEMENT_DESC inputElements[inputNums] = {};

		
		inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;	// What kind of data member is it? (3 floats, one int, 2 doubles, etc.)	
		inputElements[0].SemanticName = "POSITION";				// What semantic is used to refer to it within the Vertex shader?
		inputElements[0].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;	// Is there any offset? Or does the data member come right after the previous one?

		inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;
		inputElements[1].SemanticName = "UVCOORD";
		inputElements[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		// Create the input layout, referring to the descriptions made, and the vertex shader blob.
		Graphics::Device->CreateInputLayout(
			inputElements,							// Array of descriptions
			inputNums,										// How many data members does each vertex have?
			vertexShaderBlob->GetBufferPointer(),	// Where is the vertex shader blob located?
			vertexShaderBlob->GetBufferSize(),		// How big is the vertex shader blob?
			inputLayout.GetAddressOf());			// Where should the D3D11 Input Layout be linked once created?
	}

	// -- BLEND STATE -- 
	{
		// REMEMBER - For this blend state to take proper effect, the Z BUFFER MUST BE DISABLED!!!
		// This is done through the Graphics helper functions EnableZBuffer and DisableZBuffer

		D3D11_BLEND_DESC blendStateDesc = {};
		blendStateDesc.IndependentBlendEnable = false;
		blendStateDesc.AlphaToCoverageEnable = false;

		blendStateDesc.RenderTarget[0].BlendEnable = true;
		
		blendStateDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
		
		blendStateDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
		blendStateDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;

		blendStateDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
		blendStateDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;

		blendStateDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
		Graphics::Device->CreateBlendState(&blendStateDesc, blendState.GetAddressOf());
	}

	// -- SAMPLER STATE CREATION --
	{
		D3D11_SAMPLER_DESC samplerDesc = {};
		samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
		samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
		samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
		samplerDesc.BorderColor[3] = 0.0f; // Setting alpha of the border color to 0
		samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

		Graphics::Device->CreateSamplerState(&samplerDesc, samplerState.GetAddressOf());
	}
}

// -- RENDERING PIPELINE --

// -- INPUT ASSEMBLER -- 
// The vertex and index buffers have been created on the GPU. The state of the GPU has been described. 
// Based on the topology set, the vertices are grouped into primitives (shapes). 
// The vertices are the "input". The input assembler launches N instances of the vertex shader, where N = total number of vertices in the vertex buffer
// 
// -- VERTEX SHADER -- 
// Shaders are scripts that can be run in parallel on the GPU. Each shader serves a different purpose. 
// Shaders must be provided. If nothing is provided, then the pipeline does not work
// Shaders can be fed in bits of constant data through a constant buffer.
// Vertex shaders are used to transform and project each vertex through matrix multiplication. 
// Transforming and projecting is necessary to depict 3D objects accurately. They convert the vertex coordinates from their local space to global space.
// The vertex shader also passes on the data unique to each vertex -> color, UVs, normals, etc.
// 
// -- RASTERIZER --
// Rasterize -> To determine the pixels on screen that make up a projected primitive(triangle). 
// Rasterizers improve runtime performance by determining what should not be rendered -> (back facing the camera, offscreen clipping)
// Rasterizers also interpolate the data across pixels from vertex to vertex, crucial for implementing object shading in the pixel shader. 
// Rasterizers launch N instances of the pixel shader, where N = total number of rasterized pixels, that is, pixels making up primitives!
// 
// -- PIXEL SHADER --
// Must return, at the very least an RGBA value
// For every RASTERIZED pixel, not for every pixel on screen. 
// This is the costliest part of the pipeline. All the texturing, lighting effects are applied here. 
// 
// -- OUTPUT MERGER --
// The Ouput Merger takes the results of the pixel shader for every object in scene and "merges" them. 
// For 3D environments, the depth buffer must be enabled. The depth buffer tracks the distance of a surface from the "camera" via a pixel color. 
// The pixel color in the depth buffer is only changed if it detects an object closer to the camera?
// By default, the Ouput Merger renders objects on top of each other, with NO REGARD FOR ALPHA VALUES. 
// D3D11 follows a "double buffering" setup. There are two ouput buffers (2D array of pixel color values) used to display results on-screen.
// The back buffer is written to, and stores the rendering results as they are calculated. 
// The front buffer is the frame being presented to the person. 
// The front and back buffers are swapped every frame. 
// 



void Box::Draw(float deltaTime)
{
	if (kind == CornerOrnament) { return; }

	// -- BRIEF --
	{
		// Before we draw, we need to know which vertices to render, in what order, in what manner, which shaders to use, at minimum.
		// 
		// Several other options such as which faces to draw/cull, whether to fill in objects or render them as wireframes,
		// whether to use a depth buffer or not, must also be answered 
		// 
		// An API state object known as a Rasterizer State Object, holds some of these settings
		// An API state object is a resource too! Necessary for rendering data. Thus, it follows the same flow as RESOURCE CREATION
		// Minimum non-zero values for a Rasterizer State Description needed are: cull mode(what to ignore), fill mode(wireframe, solid, etc.), depth buffer (depth clip enable)
			
		// The Blend state for the output merger has been created and defined already, we simply need to set it. 
	}

	// -- SET TOPOLOGY --
	{
		// The kind of shapes we are drawing -> lines, triangles, interjoined strips, etc.
		Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}

	// -- SET INPUT LAYOUT -- 
	{
		Graphics::Context->IASetInputLayout(inputLayout.Get());
	}

	// -- SET SHADERS -- 
	{
			
		Graphics::Context->VSSetShader(vertexShader.Get(), 0, 0);
		switch (kind) 
		{
			case NormalBox:
				Graphics::Context->PSSetShader(pixelShader.Get(), 0, 0);
				break;

			case SmoothLine:
				Graphics::Context->PSSetShader(smoothLinePixelShader.Get(), 0, 0);
				break;

			case Circle:
				Graphics::Context->PSSetShader(circlePixelShader.Get(), 0, 0);
				break;
		}
			
	}

	// -- BIND VERTEX AND INDEX BUFFERS --
	{
		UINT stride = sizeof(Vertex); // How big is one vertex of this particular object?
		UINT offset = 0; // Start from the beginning or some bytes after?

		switch (kind) 
		{
			case SmoothLine:
				Graphics::Context->IASetVertexBuffers(0, 1, smoothLineVertexBuffer.GetAddressOf(), &stride, &offset);
				Graphics::Context->IASetIndexBuffer(smoothLineIndexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
				break;

			default:
				Graphics::Context->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), &stride, &offset);
				Graphics::Context->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
				break;
		}
			
	}

	// -- WRITE TO AND BIND CONSTANT BUFFER --
	{
		// Writing data to buffer -> OLD 
		// D3D11_MAPPED_SUBRESOURCE mappedBuffer = {};
		// Graphics::Context->Map(constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedBuffer);
		// memcpy(mappedBuffer.pData, &data, sizeof(BoxData));
		// Graphics::Context->Unmap(constantBuffer.Get(), 0);

		// Binding buffer -> OLD
		// Graphics::Context->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());
		data.onePixelSize.x = 2.0f / Window::Width();
		data.onePixelSize.y = 2.0f / Window::Height();
		Graphics::FillAndBindNextConstantBuffer(&data, sizeof(Box_VS_Data), D3D11_VERTEX_SHADER, 0);
	}

	// -- SET OUTPUT MERGER STATE / BLEND STATE --
	// -- DISABLE DEPTH BUFFER --
	{
		//Graphics::Context->OMSetBlendState(blendState.Get(), NULL, 0xffffff);
	}
		
	// -- DRAW TRIANGLES BASED ON INDICES --
	switch (kind) 
	{
		case SmoothLine:
			Graphics::Context->DrawIndexed(smoothIndexCount,0,0);
			break;

		default:
			Graphics::Context->DrawIndexed(indexCount,0,0);
			break;
	}
	
}

void Box::DrawCornerOrnament(ID3D11ShaderResourceView** address, DirectX::XMFLOAT2 i, DirectX::XMFLOAT2 size, float percentage)
{

	// -- SET TOPOLOGY --
	{
		// The kind of shapes we are drawing -> lines, triangles, interjoined strips, etc.
		Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}

	// -- SET INPUT LAYOUT -- 
	{
		Graphics::Context->IASetInputLayout(inputLayout.Get());
	}

	// -- SET SHADERS -- 
	{
		Graphics::Context->VSSetShader(vertexShader.Get(), 0, 0);
		Graphics::Context->PSSetShader(cornerPixelShader.Get(), 0, 0);
	}

	// -- SET SHADER RESOURCE AND SAMPLER STATE! --
	{
		//Graphics::Context->PSSetShaderResources(0, 1, address);
		Graphics::Context->PSSetSamplers(0, 1, samplerState.GetAddressOf());
		
	}

	// -- BIND VERTEX AND INDEX BUFFERS --
	{
		UINT stride = sizeof(Vertex); // How big is one vertex of this particular object?
		UINT offset = 0; // Start from the beginning or some bytes after?
		Graphics::Context->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), &stride, &offset);
		Graphics::Context->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
	}

	// -- SET OUTPUT MERGER STATE / BLEND STATE --
	{
		//Graphics::Context->OMSetBlendState(blendState.Get(), NULL, 0xffffff);
	}

	// -- SETTING UP STRUCT FOR 4 DRAW CALLS--
	{
		data.onePixelSize.x = 2.0f / Window::Width();
		data.onePixelSize.y = 2.0f / Window::Height();
		data.boxSize = size;
		inset = i;
	}

	// -- DRAW 4 CORNERS --
	
	// The constant data for ornamental corners needs to hold one percentage value for opacity. 
	// Rather than assigning it repeatedly in FlipXYAndBind, I'm adding it here. 
	cornerOData.opacityPercentage = percentage;
	FlipXYAndBind(false, false);
	Graphics::Context->DrawIndexed(indexCount, 0, 0);
	FlipXYAndBind(true, false);
	Graphics::Context->DrawIndexed(indexCount, 0, 0);
	FlipXYAndBind(false, true);
	Graphics::Context->DrawIndexed(indexCount, 0, 0);
	FlipXYAndBind(true, true);
	Graphics::Context->DrawIndexed(indexCount, 0, 0);

	// -- UNBIND ANY SHADER RESOURCES --
	ID3D11SamplerState* null[1] = { nullptr };
	Graphics::Context->PSSetSamplers(0, 1, null);

}