// Struct representing a single vertex worth of data
// - This should match the vertex definition in our C++ code
// - By "match", I mean the size, order and number of members
// - The name of the struct itself is unimportant, but should be descriptive
// - Each variable must have a semantic, which defines its usage
struct VertexShaderInput
{
	// Data type
	//  |
	//  |   Name          Semantic
	//  |    |                |
	//  v    v                v
    float3 localPosition : POSITION; // XYZ position
    float2 uv : UVCOORD; // UV position
};

// Struct representing the data we're sending down the pipeline
// - Should match our pixel shader's input (hence the name: Vertex to Pixel)
// - At a minimum, we need a piece of data defined tagged as SV_POSITION
// - The name of the struct itself is unimportant, but should be descriptive
// - Each variable must have a semantic, which defines its usage
struct VertexToPixel
{
	// Data type
	//  |
	//  |   Name          Semantic
	//  |    |                |
	//  v    v                v
    float4 screenPosition : SV_POSITION; // XYZW position (System Value Position)
    float4 color : COLOR; // RGBA color
	
    float2 uv : UVCOORD; // UV coordinates -> 0, 1
    float smoothIntensity : SMOOTHING; // How close to the edge should blending be?
};

struct RippleVertexToPixel
{
	// Data type
	//  |
	//  |   Name          Semantic
	//  |    |                |
	//  v    v                v
    float4 screenPosition : SV_POSITION; // XYZW position (System Value Position)
    
	
    float2 uv : UVCOORD; // UV coordinates -> 0, 1
    int2 backgroundSize : BACKGROUND_SIZE; // Dimensions of buffer for 
   
};

struct GlyphVertexToPixel
{
    float4 screenPosition : SV_POSITION; // XYZW position (System Value Position)
    float2 uv : UVCOORD; // uv coordinates for sampling
};

struct GreekVertexToPixel
{
    float4 screenPosition : SV_POSITION; // XYZW Position
    float2 uv : UVCOORD; // uv coordinates for sampling the texture
    
    int2 scrollFlip : SCROLL_FLIP; // Is the element scrolling, is the element flipped along the y-axis?
    float textureIndex : TEXTURE_INDEX; // Which texture are we sampling from?
    
};




