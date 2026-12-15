#include "Game.h"
#include "Graphics.h"
#include "Vertex.h"
#include "Input.h"
#include "PathHelpers.h"
#include "Window.h"

#include "Box.h"
#include "BackgroundRipple.h"
#include "Branch.h"
#include "CornersOrnament.h"
#include "LineOfText.h"
#include "GreekBox.h"

// ImGui header files
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_dx11.h"
#include "ImGui/imgui_impl_win32.h"


#include <DirectXMath.h>



// For the DirectX Math library
using namespace DirectX;


Branch* branch;
Box* renderBox;
BackgroundRipple* ripplesBG;
LineOfText* testDrive;
CornersOrnament* corners;
GreekBox* greekBox;

float branchAttr[2];
float cornerAttr[2];
float rippleAttr[5];
float greekBoxAttr[3];


// --------------------------------------------------------
// The constructor is called after the window and graphics API
// are initialized but before the game loop begins
// --------------------------------------------------------
Game::Game()
{
	Game::ImGuiInitialize();
	branchAttr[0] = 490;
	branchAttr[1] = 280;
	cornerAttr[0] = 30;
	cornerAttr[1] = 40;
	greekBoxAttr[0] = 180;
	greekBoxAttr[1] = 220;
	greekBoxAttr[2] = 30;
	
	renderBox = new Box(); // ready to use
	ripplesBG = new BackgroundRipple(Window::Width(), Window::Height());
	testDrive = new LineOfText(410, 450);
	greekBox = new GreekBox(greekBoxAttr[2]);
	
	corners = new CornersOrnament(renderBox);
	corners->ScaleWithWidth(50);

	branch = new Branch(renderBox, 80, 80, 70, 50, 50, 50);
	branch->AddNode(50, -20, 25);
	branch->AddNode(50, 50, 45);
	branch->AddNode(50, -20, 45);
	branch->AddNode(50, 50, 30);
	branch->AddNode(50, -20, 30);
	branch->AddNode(50, 50, 30);
	branch->AddNode(50, -20, 30);
	branch->AddNode(50, 50, 20);
	
	branch->AddNode(40, -20, 100); // Does not add false node!
	branch->CalculateRDAngles();
	branch->CalculateSummedDistance(7);
	branch->ToggleEnable(true);
	branch->ToggleIncrDecr(false);
	
	branch->SetDistCovered(800);
	//branch->PopNode();

	corners->SetInset(cornerAttr[0], cornerAttr[1]);
}

void Game::ImGuiInitialize() 
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui_ImplWin32_Init(Window::Handle());
	ImGui_ImplDX11_Init(Graphics::Device.Get(), Graphics::Context.Get());
	ImGui::StyleColorsDark();
}

void Game::ImGuiUpdate(float deltaTime) 
{
	// Feed fresh data to ImGui
	ImGuiIO& io = ImGui::GetIO();
	io.DeltaTime = deltaTime;
	io.DisplaySize.x = (float)Window::Width();
	io.DisplaySize.y = (float)Window::Height();
	// Reset the frame
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	// Relay new input from mouse and keyboard
	Input::SetKeyboardCapture(io.WantCaptureKeyboard);
	Input::SetMouseCapture(io.WantCaptureMouse);

	Game::ImGuiBuildUI();
}

void Game::ImGuiBuildUI() 
{
	ImGui::Begin("Testing...");
	static ImGuiSliderFlags flags = ImGuiSliderFlags_None;

	if (ImGui::TreeNode("Branch"))
	{	
		ImGui::DragFloat("Pos X (0 -> Screen Width)", &branchAttr[0], 0.5f, 0.0f, Window::Width(), "%.3f", flags);
		ImGui::DragFloat("Pos Y (0 -> Screen Height)", &branchAttr[1], 0.5f, 0.0f, Window::Height(), "%.3f", flags);
		ImGui::TreePop();
	}

	if (ImGui::TreeNode("Corner Ornament")) 
	{
		ImGui::DragFloat("Inset X (0 -> 50)", &cornerAttr[0], 0.5f, 0.0f, 50, "%.3f", flags);
		ImGui::DragFloat("Inset Y (0 -> 50)", &cornerAttr[1], 0.5f, 0.0f, 50, "%.3f", flags);
		ImGui::TreePop();
	}

	if (ImGui::TreeNode("Ripple")) 
	{
		ImGui::ColorEdit3("Ripple Color", &rippleAttr[0], flags);
		ImGui::DragFloat("Ripple Intensity (50 -> 255)", &rippleAttr[3], 0.5f, 50, 3000, "%.3f", flags);
		ImGui::InputFloat("Ripple Damping Factor (0.5 -> 0.9999)", &rippleAttr[4], 0, 0, "%.3f", flags);
		ImGui::TreePop();
	}

	if (ImGui::TreeNode("Greek Box")) 
	{
		ImGui::Image((ImTextureID)(intptr_t)greekBox->textureMapSRV.Get(), ImVec2(200, 108));
		ImGui::DragFloat("Pos X (0 -> Screen Width)", &greekBoxAttr[0], 0.5f, 0.0f, Window::Width(), "%.3f", flags);
		ImGui::DragFloat("Pos Y (0 -> Screen Height)", &greekBoxAttr[1], 0.5f, 0.0f, Window::Height(), "%.3f", flags);
		ImGui::DragFloat("Anta Width (11 -> 400)", &greekBoxAttr[2], 0.5f, 11, 400, "%.3f", flags);
		ImGui::TreePop();
	}


	ImGui::End();
}

// --------------------------------------------------------
// Clean up memory or objects created by this class
// 
// Note: Using smart pointers means there probably won't
//       be much to manually clean up here!
// --------------------------------------------------------
Game::~Game()
{
	// Clean Up ImGui
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	// Clean Up pointers to objects
	delete branch;
	delete renderBox;
	delete ripplesBG;
	delete testDrive;
	delete greekBox;
	
}


// --------------------------------------------------------
// Handle resizing to match the new window size
//  - Eventually, we'll want to update our 3D camera
// --------------------------------------------------------
void Game::OnResize()
{
}


// --------------------------------------------------------
// Update your game here - user input, move objects, AI, etc.
// --------------------------------------------------------
void Game::Update(float deltaTime, float totalTime)
{
	Game::ImGuiUpdate(deltaTime);

	if (Input::MouseLeftPress()) 
	{
		branch->ToggleIncrDecr();
	}

	
	corners->Update();
	branch->SetOffset(branchAttr[0], branchAttr[1]);
	ripplesBG->SetDropColorIntensityDamping(&rippleAttr[0]);
	ripplesBG->Update(deltaTime);
	greekBox->Update(deltaTime);
	greekBox->SetScaling(greekBoxAttr[2]);
	greekBox->SetOffset(greekBoxAttr[0], greekBoxAttr[1]);

	// Example input checking: Quit if the escape key is pressed
	if (Input::KeyDown(VK_ESCAPE))
		Window::Quit();
}


// --------------------------------------------------------
// Clear the screen, redraw everything, present to the user
// --------------------------------------------------------
void Game::Draw(float deltaTime, float totalTime)
{
	// Frame START
	// - These things should happen ONCE PER FRAME
	// - At the beginning of Game::Draw() before drawing *anything*
	{
		// Clear the back buffer (erase what's on screen) and depth buffer
		// 0.4f, 0.6f, 0.75f, 0.0f
		const float color[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		Graphics::Context->ClearRenderTargetView(Graphics::BackBufferRTV.Get(),	color);
		Graphics::Context->ClearDepthStencilView(Graphics::DepthBufferDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
	}

	Graphics::DisableZBuffer();

	// Frame DRAW
	{
		ripplesBG->Draw(deltaTime);

		// -- BRANCHES --
		branch->ChangeDistance(deltaTime*30);
		branch->Draw();

		corners->Draw(deltaTime);

		testDrive->Draw();

		greekBox->Draw();
	}

	Graphics::EnableZBuffer();

	// Frame END
	// - These should happen exactly ONCE PER FRAME
	// - At the very end of the frame (after drawing *everything*)
	{
		// Draw ImGui
		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

		// Present at the end of the frame
		bool vsync = Graphics::VsyncState();
		Graphics::SwapChain->Present(
			vsync ? 1 : 0,
			vsync ? 0 : DXGI_PRESENT_ALLOW_TEARING);

		// Re-bind back buffer and depth buffer after presenting
		Graphics::Context->OMSetRenderTargets(
			1,
			Graphics::BackBufferRTV.GetAddressOf(),
			Graphics::DepthBufferDSV.Get());
	}
}



