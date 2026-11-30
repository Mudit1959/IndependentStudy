#include "ShaderInclude.hlsli"

cbuffer BoxData : register(b0)
{
    float2 offset;
    float2 onePixelSize;
	
    float2 boxSize;
    float opacity;
    float angle;
    
    float3 color;
    float smoothIntensity;
	
}



// --------------------------------------------------------
// The entry point (main method) for our vertex shader
// 
// - Input is exactly one vertex worth of data (defined by a struct)
// - Output is a single struct of data to pass down the pipeline
// - Named "main" because that's the default the shader compiler looks for
// --------------------------------------------------------
VertexToPixel main( VertexShaderInput input )
{
	// Set up output struct
	VertexToPixel output;
	
	// At this point, we have the original quad
	// *--------* top left is the origin to rotate around 
	// |		|
	// |		|
	// *--------*
    float4 finalPos = float4(input.localPosition, 1.0f);
	
    // Calculate the increment of one pixel one screen both along the X and Y axes
    // This is calculated one-time on the CPU-side, to make it easier on the GPU
    
	// Scaling needs to take place in two stages. 
	// The first is to scale the box according to the final pixel length and height we want. 
	// Note that the vertices provided to the vertex shader must all have their coordinates and their uvs
	// to be scaled to a unit square. Otherwise, this will not work.
	
	// Since I am doing the matrix math manually, it is very important to store the X and Y in their own variables before rotation is applied!
	// Otherwise there will be all kinds of weird skewing - costed me 4 hours one day, and I figured it out on the bus back!
    float newX = finalPos.x * boxSize.x;
    float newY = finalPos.y * boxSize.y;
    
	// Treating each vertex as a vector, we rotate it. 
	// This can be derived mathematically using trignometric identities
	// sin(a +- b) = sin(a)cos(b) +- cos(a)sin(b)
	// cos(a +- b) = cos(a)cos(b) -+ sin(a)sin(b)
	
	// I implemented clockwise rotation, which helped me refresh my math skills too!
    finalPos.x = (newX * cos(angle)) + (newY * sin(angle));
    finalPos.y = (newY * cos(angle)) - (newX * sin(angle));
	
	// Once the points have been shifted, we now apply the single pixel ratio calculated for each axis 
	// to correctly map it on screen.
	// This is the 'second scaling'. - costed me 1 hour to figure out
    finalPos.x *= (onePixelSize.x);
    finalPos.y *= (onePixelSize.y);
    
	
	// Then Translate -> using the single pixel increments calculated before, translate the vertices
	// The vertices are translated from the top left corner of the screen, with positive X to the right, and positive Y going down.
    finalPos.x += -1 + (onePixelSize.x * offset.x);
    finalPos.y += 1 - (onePixelSize.y * offset.y);

	// Here we're essentially passing the input position directly through to the next
	// stage (rasterizer), though it needs to be a 4-component vector now.  
	// - To be considered within the bounds of the screen, the X and Y components 
	//   must be between -1 and 1.  
	// - The Z component must be between 0 and 1.  
	// - Each of these components is then automatically divided by the W component, 
	//   which we're leaving at 1.0 for now (this is more useful when dealing with 
	//   a perspective projection matrix, which we'll get to in the future).
	
	// In this case, since everything is 2D, I do not care about the z or w values. 
	// Note the z buffer is disabled during the rendering of 2D objects. 
	// There must be a different way to differentiate between UI elements.
	
	output.screenPosition = finalPos;
    
	// Pass the color through 
	// - The values will be interpolated per-pixel by the rasterizer
	// - We don't need to alter it here, but we do need to send it to the pixel shader
    output.color = float4(color.rgb, opacity);
    output.uv = input.uv;
    output.smoothIntensity = smoothIntensity;

	// Whatever we return will make its way through the pipeline to the
	// next programmable stage we're using (the pixel shader in this case)
	return output;
}