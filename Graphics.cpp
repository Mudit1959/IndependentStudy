#include "Graphics.h"
#include <dxgi1_6.h>


// Tell the drivers to use high-performance GPU in multi-GPU systems (like laptops)
extern "C"
{
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001; // NVIDIA
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; // AMD
}

namespace Graphics
{
	// Annonymous namespace to hold variables
	// only accessible in this file
	namespace
	{
		bool apiInitialized = false;
		bool supportsTearing = false;
		bool vsyncDesired = false;
		BOOL isFullscreen = false;

		D3D_FEATURE_LEVEL featureLevel{};

	}
}

// Getters
bool Graphics::VsyncState() { return vsyncDesired || !supportsTearing || isFullscreen; }
std::wstring Graphics::APIName() 
{ 
	switch (featureLevel)
	{
	case D3D_FEATURE_LEVEL_10_0: return L"D3D10";
	case D3D_FEATURE_LEVEL_10_1: return L"D3D10.1";
	case D3D_FEATURE_LEVEL_11_0: return L"D3D11";
	case D3D_FEATURE_LEVEL_11_1: return L"D3D11.1";
	default: return L"Unknown";
	}
}

// --------------------------------------------------------
// Initializes the Graphics API, which requires window details.
// 
// windowWidth     - Width of the window (and our viewport)
// windowHeight    - Height of the window (and our viewport)
// windowHandle    - OS-level handle of the window
// vsyncIfPossible - Sync to the monitor's refresh rate if available?
// --------------------------------------------------------
HRESULT Graphics::Initialize(unsigned int windowWidth, unsigned int windowHeight, HWND windowHandle, bool vsyncIfPossible)
{
	// Only initialize once
	if (apiInitialized)
		return E_FAIL;

	// Save desired vsync state, though it may be stuck "on" if
	// the device doesn't support screen tearing
	vsyncDesired = vsyncIfPossible;

	// Determine if screen tearing ("vsync off") is available
	// - This is necessary due to variable refresh rate displays
	Microsoft::WRL::ComPtr<IDXGIFactory5> factory;
	if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
	{
		// Check for this specific feature (must use BOOL typedef here!)
		BOOL tearingSupported = false;
		HRESULT featureCheck = factory->CheckFeatureSupport(
			DXGI_FEATURE_PRESENT_ALLOW_TEARING,
			&tearingSupported,
			sizeof(tearingSupported));

		// Final determination of support
		supportsTearing = SUCCEEDED(featureCheck) && tearingSupported;
	}

	// This will hold options for DirectX initialization
	unsigned int deviceFlags = 0;

#if defined(DEBUG) || defined(_DEBUG)
	// If we're in debug mode in visual studio, we also
	// want to make a "Debug DirectX Device" to see some
	// errors and warnings in Visual Studio's output window
	// when things go wrong!
	deviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

	// Create a description of how our swap
	// chain should work
	DXGI_SWAP_CHAIN_DESC swapDesc = {};
	swapDesc.BufferCount		= 2;
	swapDesc.BufferDesc.Width	= windowWidth;
	swapDesc.BufferDesc.Height	= windowHeight;
	swapDesc.BufferDesc.RefreshRate.Numerator = 60;
	swapDesc.BufferDesc.RefreshRate.Denominator = 1;
	swapDesc.BufferDesc.Format	= DXGI_FORMAT_R8G8B8A8_UNORM;
	swapDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	swapDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	swapDesc.BufferUsage		= DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapDesc.Flags				= supportsTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
	swapDesc.OutputWindow		= windowHandle;
	swapDesc.SampleDesc.Count	= 1;
	swapDesc.SampleDesc.Quality = 0;
	swapDesc.SwapEffect			= DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapDesc.Windowed			= true;

	// Result variable for below function calls
	HRESULT hr = S_OK;

	// Attempt to initialize Direct3D 11.1
	D3D_FEATURE_LEVEL level_11_1 = D3D_FEATURE_LEVEL_11_1;
	hr = D3D11CreateDeviceAndSwapChain(
		0,							// Video adapter (physical GPU) to use, or null for default
		D3D_DRIVER_TYPE_HARDWARE,	// We want to use the hardware (GPU)
		0,							// Used when doing software rendering
		deviceFlags,				// Any special options
		&level_11_1,				// Specifying DirectX 11.1 only
		1,							// The number of feature levels in the above param
		D3D11_SDK_VERSION,			// Current version of the SDK
		&swapDesc,					// Address of swap chain options
		SwapChain.GetAddressOf(),	// Pointer to our Swap Chain pointer
		(ID3D11Device**)Device.GetAddressOf(),	// Pointer to our Device pointer
		&featureLevel,							// Retrieve exact API feature level in use
		(ID3D11DeviceContext**)Context.GetAddressOf());	// Pointer to our Device Context pointer
	
	// Did 11.1 initialization fail?  If so, try 11.0
	if (hr == E_INVALIDARG)
	{
		hr = D3D11CreateDeviceAndSwapChain(
			0,							// Video adapter (physical GPU) to use, or null for default
			D3D_DRIVER_TYPE_HARDWARE,	// We want to use the hardware (GPU)
			0,							// Used when doing software rendering
			deviceFlags,				// Any special options
			0,							// Leave out the array of options to use the highest version available
			0,							// The number of feature levels in the above param
			D3D11_SDK_VERSION,			// Current version of the SDK
			&swapDesc,					// Address of swap chain options
			SwapChain.GetAddressOf(),	// Pointer to our Swap Chain pointer
			(ID3D11Device**)Device.GetAddressOf(),	// Pointer to our Device pointer
			&featureLevel,							// Retrieve exact API feature level in use
			(ID3D11DeviceContext**)Context.GetAddressOf());	// Pointer to our Device Context pointer
	}
	
	// If it's still a failure, we're unable to initialize any version of Direct3D
	if (FAILED(hr))
	{
		return hr;
	}

	// We're set up
	apiInitialized = true;

	// Call ResizeBuffers(), which will also set up the 
	// render target view and depth stencil view for the
	// various buffers we need for rendering. This call 
	// will also set the appropriate viewport.
	ResizeBuffers(windowWidth, windowHeight);


	// Mudit Verma - Constant Ring Buffer
	// Constant buffers must be a multiple of 256 bytes big
	cbSizeBytes = 256 * 1000;
	cbOffsetBytes = 0; // Buffer is empty
	
	// The constant buffer, like any other buffer requires a buffer description
	cbSizeBytes = ((cbSizeBytes + 255) / 256) * 256; // To make certain the size is a multiple of 256
	D3D11_BUFFER_DESC ringBufferDesc = {};
	ringBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER; // What should this data be treated as - a constant buffer
	ringBufferDesc.Usage = D3D11_USAGE_DYNAMIC; // Does the data change from frame to frame - yes
	ringBufferDesc.ByteWidth = cbSizeBytes; // What is the size - an arbitrarily large multiple of 256 - 256KB
	ringBufferDesc.CPUAccessFlags = D3D10_CPU_ACCESS_WRITE; // CPU should be allowed to change data - MAP_WRITE
	ringBufferDesc.MiscFlags = 0;
	ringBufferDesc.StructureByteStride = 0;

	// Create the constant buffer as one big heap -> hence, ConstBufferHeap
	Device->CreateBuffer(&ringBufferDesc, 0, ConstBufferHeap.GetAddressOf());

	// -- DISABLE Z BUFFER STATE -- 
	D3D11_DEPTH_STENCIL_DESC depthStencilDesc = {}; // we need to create a description specifying the working of both the stencil and depth values (stored in same buffer)
	depthStencilDesc.DepthEnable = false; // Disables writing depth
	depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL; // However, we can still specify the functions for writing depth when it is enabled
	depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS; // If the depth of the pixel is less than the one present on screen, it should replace the value of the pixel
	depthStencilDesc.StencilEnable = true; // We're still writing data to the stencil portion of the buffer
	depthStencilDesc.StencilReadMask = 0xFF;
	depthStencilDesc.StencilWriteMask = 0xFF;
	depthStencilDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR;
	depthStencilDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
	depthStencilDesc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_DECR;
	depthStencilDesc.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

	Device->CreateDepthStencilState(&depthStencilDesc, noDepthBufferState.GetAddressOf());

	// -- ENABLE Z BUFFER STATE--
	depthStencilDesc.DepthEnable = true;

	Device->CreateDepthStencilState(&depthStencilDesc, defaultDepthState.GetAddressOf());


#if defined(DEBUG) || defined(_DEBUG)
	// If we're in debug mode, set up the info queue to
	// get debug messages we can print to our console
	Microsoft::WRL::ComPtr<ID3D11Debug> debug;
	Device->QueryInterface(IID_PPV_ARGS(debug.GetAddressOf()));
	debug->QueryInterface(IID_PPV_ARGS(InfoQueue.GetAddressOf()));
#endif
	
	return S_OK;
}

void Graphics::EnableZBuffer() { Context->OMSetDepthStencilState(defaultDepthState.Get(), 1); }
void Graphics::DisableZBuffer() { Context->OMSetDepthStencilState(noDepthBufferState.Get(), 0); }

// --------------------------------------------------------
// Called at the end of the program to clean up any
// graphics API specific memory. 
// 
// This exists for completeness since D3D objects generally
// use ComPtrs, which get cleaned up automatically.  Other
// APIs might need more explicit clean up.
// --------------------------------------------------------
void Graphics::ShutDown()
{
}


// --------------------------------------------------------
// When the window is resized, the underlying 
// buffers (textures) must also be resized to match.
//
// If we don't do this, the window size and our rendering
// resolution won't match up.  This can result in odd
// stretching/skewing.
// 
// width  - New width of the window (and our viewport)
// height - New height of the window (and our viewport)
// --------------------------------------------------------
void Graphics::ResizeBuffers(unsigned int width, unsigned int height)
{
	// Ensure graphics API is initialized
	if (!apiInitialized)
		return;

	BackBufferRTV.Reset();
	DepthBufferDSV.Reset();

	// Resize the swap chain buffers
	SwapChain->ResizeBuffers(
		2, 
		width, 
		height, 
		DXGI_FORMAT_R8G8B8A8_UNORM, 
		supportsTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0);

	// Grab the references to the first buffer
	Microsoft::WRL::ComPtr<ID3D11Texture2D> backBufferTexture;
	SwapChain->GetBuffer(
		0,
		__uuidof(ID3D11Texture2D),
		(void**)backBufferTexture.GetAddressOf());

	// Now that we have the texture, create a render target view
	// for the back buffer so we can render into it.
	Device->CreateRenderTargetView(
		backBufferTexture.Get(),
		0,
		BackBufferRTV.GetAddressOf());

	// Set up the description of the texture to use for the depth buffer
	// Note that the depth buffer and stencil buffer share the same texture
	// Each pixel's data is partitioned differently, as defined by the Format parameter.
	// In this case, the stencil buffer is 8 bits long -> possible values from 0 to 255
	D3D11_TEXTURE2D_DESC depthStencilBufferDesc = {};
	depthStencilBufferDesc.Width = width; // width of the screen
	depthStencilBufferDesc.Height = height; // height of the screen
	depthStencilBufferDesc.MipLevels = 1; // Mipmaps halve the size of the image at each level -> we do not want that here, as this is the depth buffer for the entire screen!
	depthStencilBufferDesc.ArraySize = 1; // number of textures in the texture array -> all data for the depth buffer is stored in one array
	depthStencilBufferDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; // 32 bits in total -> 24 for depth, 8 for stencil
	depthStencilBufferDesc.Usage = D3D11_USAGE_DEFAULT; 
	depthStencilBufferDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL; // Bind this buffer as the depth stencil view
	depthStencilBufferDesc.CPUAccessFlags = 0; // Not to be touched by the CPU
	depthStencilBufferDesc.MiscFlags = 0; 
	depthStencilBufferDesc.SampleDesc.Count = 1;
	depthStencilBufferDesc.SampleDesc.Quality = 0;

	// Create the depth buffer and its view, then 
	// release our reference to the texture
	Microsoft::WRL::ComPtr<ID3D11Texture2D> depthBufferTexture;
	Device->CreateTexture2D(&depthStencilBufferDesc, 0, &depthBufferTexture);
	Device->CreateDepthStencilView(
		depthBufferTexture.Get(),
		0,
		DepthBufferDSV.GetAddressOf()); 

	// Bind the views to the pipeline, so rendering properly 
	// uses their underlying textures
	Context->OMSetRenderTargets(
		1,
		BackBufferRTV.GetAddressOf(), // This requires a pointer to a pointer (an array of pointers), so we get the address of the pointer
		DepthBufferDSV.Get());

	// Lastly, set up a viewport so we render into
	// to correct portion of the window
	D3D11_VIEWPORT viewport = {};
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = (float)width;
	viewport.Height = (float)height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	Context->RSSetViewports(1, &viewport);

	// Are we in a fullscreen state?
	SwapChain->GetFullscreenState(&isFullscreen, 0);
}


// --------------------------------------------------------
// Prints graphics debug messages waiting in the queue
// --------------------------------------------------------
void Graphics::PrintDebugMessages()
{
	// Do we actually have an info queue (usually in debug mode)
	if (!InfoQueue)
		return;

	// Any messages?
	UINT64 messageCount = InfoQueue->GetNumStoredMessages();
	if (messageCount == 0)
		return;

	// Loop and print messages
	for (UINT64 i = 0; i < messageCount; i++)
	{
		// Get the size so we can reserve space
		size_t messageSize = 0;
		InfoQueue->GetMessage(i, 0, &messageSize);

		// Reserve space for this message
		D3D11_MESSAGE* message = (D3D11_MESSAGE*)malloc(messageSize);
		InfoQueue->GetMessage(i, message, &messageSize);
		
		// Print and clean up memory
		if (message)
		{
			// Color code based on severity
			switch (message->Severity)
			{
			case D3D11_MESSAGE_SEVERITY_CORRUPTION:
			case D3D11_MESSAGE_SEVERITY_ERROR:
				printf("\x1B[91m"); break; // RED

			case D3D11_MESSAGE_SEVERITY_WARNING:
				printf("\x1B[93m"); break; // YELLOW

			case D3D11_MESSAGE_SEVERITY_INFO:
			case D3D11_MESSAGE_SEVERITY_MESSAGE:
				printf("\x1B[96m"); break; // CYAN
			}

			printf("%s\n\n", message->pDescription);
			free(message);

			// Reset color
			printf("\x1B[0m");
		}
	}

	// Clear any messages we've printed
	InfoQueue->ClearStoredMessages();
}

/// <summary>
/// Bind constants to be used by shaders within a single large ring buffer
/// </summary>
/// <param name="data">Pointer to the constant data itself - void* pointer used because data type is unknown</param>
/// <param name="dataSizeInBytes">Size of the incoming data</param>
/// <param name="shaderType">Type of shader that'll use the constant buffers</param>
/// <param name="registerSlot">The slot for the constant buffer</param>
void Graphics::FillAndBindNextConstantBuffer(void* data, unsigned int dataSizeInBytes, D3D11_SHADER_TYPE shaderType, unsigned int registerSlot) 
{
	unsigned int incomingSize = ((dataSizeInBytes + 255) / 256) * 256; // Pad the incoming data to fit in a storage size made up of 256 byte blocks

	// If copying the incoming data will result in an overflow, *circle* back to the beginning BEFORE the copy
	if (incomingSize + cbOffsetBytes > cbSizeBytes) { cbOffsetBytes = 0; } 

	// 2. Copy the data over, by first mapping the entire ring buffer - locking it from the GPU until data has been safely copied over
	// and them using memcpy
	// Mapping -> Specify the buffer to write into from the CPU. and the kind of writing process(can be disposed, should not be disposed)
	D3D11_MAPPED_SUBRESOURCE map{};
	Context->Map(
		ConstBufferHeap.Get(),
		0,
		D3D11_MAP_WRITE_NO_OVERWRITE,
		0,
		&map);

	// memcpy -> Make sure data is written into the right address, remember we just checked if the incoming data will fit, 
	// Calculations for the address to be written to still need to be done!
	void* uploadAddress = reinterpret_cast<void*>((UINT64)map.pData + cbOffsetBytes);
	memcpy(uploadAddress, data, dataSizeInBytes);

	// UNMAP -> release the buffer, making it available to the GPU
	Context->Unmap(ConstBufferHeap.Get(), 0);

	// 3. Tell the GPU the data is ready to use, known as BINDING, by specifying byte boundaries. 
	// This is where 11.1 version is crucial. I cannot fathom why, I have been told it is
	// Since we work with HLSL, the pixel shader will jump by 16-byte blocks.
	unsigned int existingConstant = cbOffsetBytes / 16; // How many 16 byte blocks are occupied already?
	unsigned int incomingConstant = incomingSize / 16; // How many 16 byte blocks will be occupied & will need to be accessed by the shader?
	// Use a switch statement for the vertex and pixel shaders that follow the 16-byte boundary rule.
	switch (shaderType)
	{
	case D3D11_VERTEX_SHADER:
		Context->VSSetConstantBuffers1(
			registerSlot,
			1,
			ConstBufferHeap.GetAddressOf(),
			&existingConstant,
			&incomingConstant);
		break;

	case D3D11_PIXEL_SHADER:
		Context->PSSetConstantBuffers1(
			registerSlot,
			1,
			ConstBufferHeap.GetAddressOf(),
			&existingConstant,
			&incomingConstant);
		break;

	}

	// 4. Update the offset value - tells the next free space to go to after 256 byte padding has been done. 
	cbOffsetBytes += incomingSize;
}
