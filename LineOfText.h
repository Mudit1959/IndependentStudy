#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <WICTextureLoader.h>
#include "Window.h"

#include "Graphics.h" // To draw on screen from the object itself
#include "Vertex.h" // To define vertices

// Needed for a helper function to load pre-compiled shader files
#pragma comment(lib, "d3dcompiler.lib")
#include <d3dcompiler.h>

#include "PathHelpers.h"

// Excellent resources
// Minimal D3D11 Text renderer - https://gist.github.com/d7samurai/95d9d34795418b49d96b64cf473abfec#file-texture-h
// Adventures in Text Rendering - https://www.warp.dev/blog/adventures-text-rendering-kerning-glyph-atlases
// AxleOS - Writing a TrueType Font Renderer - https://axleos.com/writing-a-truetype-font-renderer/#minimalist-text-renderer
// Font Atlas Generator - https://lucide.github.io/Font-Atlas-Generator/

// -- BRIEF --
// A font specifies the way a set of characters should be displayed using vector graphics. A set of fonts is known as a font-face or family.
// To display these graphics using the GPU, I need to convert the vector graphics into a bitmap image I can sample from. This is known as the "atlas". 
// Using the font altas generator, I created a font atlas map of the Hina Mincho font available under the open licence on Google Fonts
// The final dimensions of the map are 32768 x 175 px
// All the glyphs are on one row
// The width of each cell is 128 px
// The height of each cell is 175 px - to prevent clipping when sampling with a standard width and height
// The website had a toggle for clipping cells, which was essential to see if the glyphs were escaping the cell
// The font size was 85 pt, and a transparent background was used for the texture

#define ATLAS_WIDTH 32768.0f
#define ATLAS_HEIGHT 2800.0f
#define ATLAS_CELL_PIXEL_WIDTH 128.0f
#define ATLAS_CELL_PIXEL_HEIGHT 175.0f
#define ATLAS_ROWS 256
#define ATLAS_COLS 1
#define FRAME_TIME_PERIOD 1/60.0f;
#define MAX_SB_SIZE 400
#define TEST_TEXT "Are you ready?"

// Every line of text consists of several characters
// My initial idea was to treat each character like a quad, rendering several quads in a row. 
// This would require creating a vertex and index buffer for one quad - 4 vertices, 6 indices, setting the vertices to a standard size (BUT variable offset),
// and using that one quad with several DrawIndexed calls (2 traingles) to render all the text. 

// d7samurai's implementation is far more efficient, using one DrawInstanced call to render all the text present on screen. 
// d7samurai's idea is to have a structured buffer that holds all the necessary data for each letter (coordinates to sample from in the texture map, the position of the letter in the whole line, etc.)
// WORK - I will eventually work on this to be able to write out entire paragraphs, but am beginning with one line, that can appear and disappear smoothly with a wipe-out effect. 
// Each line of text must be loaded with a string. 
// The total width of the line must be stored somewhere. 
// The line has a position relative to the top-left coordinate of the screen.
// The time must be tracked for the wipeout effect.

// WORK - I will implement kerning in a customizable manner for each font file. 
// This means having a lookup table of sorts - a 2D array storing the spacing between two characters (2D to account for swapped order of two characters -> "ab" "ba")
// The contents of the kerning must be written to a text file. 

// With instance rendering (https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-drawinstanced)
// I can tell the GPU -> hey, give me n vertices for this instance. 
// Remember, vertices are just packets of data. These vertices will hold the bare minimum : a screen-space homogenous coordinate, and a color value
// Each vertex has an ID attached to it, and you can specify the starting ID when calling DrawInstanced(). 
// Similarly, each instance will also carry it's own ID, and you can specify the increment of the instance in the method. 
// Note that the GPU automatically increments the instanceID, the parameter in DrawInstanced is a way to add yet another increment - use case?

// In my implementation, I do not need a vertex or index buffer. Good practice with drawing instances.


// I need a texture to sample from, and I need to preload it with the correct font atlas png.
// WORK - I will work to implement a system where I can switch between fonts and their appropriate kernings
// I need to create the texure on the GPU, and store its view.
// I need a sampler state to sample colors from the texture.
// I could implement a transparent blend state, but I see no need for it considering every other element sets that same blend state


// I also need to define the structured buffer that will be used by the instanced vertex shaders to display text. 
// The maximum capacity of a structured buffer is, I assume, the same as a constant buffer -> 4096 blocks of 16 bytes? By lookng at d7samurai's code
// The structured buffer must hold:
// the cell number of the glyph in the texture
// a kerning value for adjusting distance- float
// The structured buffer must be loaded with data specific to the string I want to display. 

// There are some constants to be used too, for easy resizing and positioning within the vertex shader
// a ratio for cell width and cell height - float
// a scaling factor for the final display height and width on screen - float
// jump by cell width along UV x axis, jump by cell height along uv y axis- float2
// one pixel along the x and y axes of the screen - float2
// the whole offset of the line in pixels - float2


// Constants for the pixel shader include
// a color value for the text

// 0(x=0,y=0) ---- 1(1,0)
// 2(0,1) ---- 3(1,1)
// Each vertex's screen position within an instance will be pushed by the atlas cell width/height pixel value * the uv value
// UV x value = vertexID % 2
// UV y value = vertexID / 2
// Each instance's offset will be pushed by a value proportional to the atlas cell width for now. With the kerning table implemented, the letter spacing can be adjusted and saved.

/// <summary>
/// Each letter will need to refer to its index in the atlas (atlasValue) and a kerning value
/// </summary>
struct sbData 
{
	int atlasValue;
	float kerning;
};

struct glyph_VS_Constants
{
	float widthToHeightRatio; 
	float lineHeight;
	DirectX::XMFLOAT2 jumpUV;

	DirectX::XMFLOAT2 onePixelSize;
	DirectX::XMFLOAT2 wholeOffset;
};

class LineOfText
{

public:
	LineOfText(float x, float y);
	~LineOfText();
	void CreateStructuredBuffer();
	//void LoadFonts();
	void LoadSampler();
	void LoadShaders();

	void Draw();

	


private:
	sbData* glyphInfo;
	glyph_VS_Constants cbData;
	int glyphCount;

	float ratioWidthToHeight; // This ratio establishes a line with a glyph height of 1 pixel
	int lineHeight; // This sets the height of the glyph and proportionally increases their width too

	int pixelLength; // Length of the line of text in pixels
	DirectX::XMFLOAT2 wholeOffset; // Where is the line located from the top-left corner of the screen?
	float timePassed; // To track time between frames and add until the desired FPS duration
	float kerning[256] = { 0 }; // Kerning look-up 

	// -- POINTERS TO GPU RESOURCES --
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> atlasSRV;
	Microsoft::WRL::ComPtr <ID3D11Buffer> glyphSB;
	Microsoft::WRL::ComPtr <ID3D11ShaderResourceView> glyphSB_SRV;
	Microsoft::WRL::ComPtr <ID3D11SamplerState> samplerState;

	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader;

	// -- PATHS AND BLOBS--
	std::wstring vsPath, psPath;
	ID3DBlob* vertexBlob;
	ID3DBlob* pixelBlob;

	
};

