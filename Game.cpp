#include "Game.h"
#include "Graphics.h"
#include "Vertex.h"
#include "Input.h"
#include "PathHelpers.h"
#include "Window.h"
#include "Mesh.h"
#include "BufferStructs.h"

#include <DirectXMath.h>

#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_dx11.h"
#include "ImGui/imgui_impl_win32.h"
#include "GameEntity.h"
#include "Camera.h"
#include "Material.h"
#include "Lights.h"
#include "Texture2D.h"

#include "Helpers.h"
#include <d3d11shadertracing.h>
#include <wrl/client.h>
#include <WICTextureLoader.h>

#include <unordered_map>
#include <memory>
#include <array>
#include <cmath>
#include <vector>
#include <string>
#include "Sky.h"
#include "SamplerCon.h"

// The Color mode for the project: (DARKMODE / LIGHTMODE)
#define DARKMODE

// Shoud ImGui display, will also display if DEBUG is defined
#define ENABLE_IMGUI

#define ImGui_Window(windowName, block) ImGui::Begin(windowName); { block } ImGui::End();
#define MakeSkyPaths(path) { FixPath(ASSETS_PATH + path + L"right.png"), FixPath(ASSETS_PATH + path + L"left.png"), FixPath(ASSETS_PATH + path + L"up.png"), FixPath(ASSETS_PATH + path + L"down.png"), FixPath(ASSETS_PATH + path + L"front.png"), FixPath(ASSETS_PATH + path + L"back.png") }
#define GetAssetPath(subpath) FixPath(ASSETS_PATH + subpath).c_str()
#define DeviceAndContextGet Graphics::Device.Get(), Graphics::Context.Get()

// For the DirectX Math library
using namespace DirectX;
using namespace Microsoft::WRL;

static std::wstring ASSETS_PATH = L"../../Assets/";

bool displayDemoPanel = true;

ComPtr<ID3D11VertexShader> vertexShader;
ComPtr<ID3D11PixelShader> pixelShader;
ComPtr<ID3D11VertexShader> shadowVS;
ComPtr<ID3D11VertexShader> fullscreenVS;
ComPtr<ID3D11PixelShader> blurPS;

// -- Temp Variables for current Assignment --
// 
// Shadows
#define SHADOW_MAP_RESOLUTION 1024
ComPtr<ID3D11DepthStencilView> shadowDSV;
DirectX::XMFLOAT4X4 lightViewMatrix;
DirectX::XMFLOAT4X4 lightProjectionMatrix;
ComPtr<ID3D11Texture2D> shadowTexture;
ComPtr<ID3D11RasterizerState> shadowRasterizer;

// Post Processing
float blurRadius = 1.0;
FogData fogData = {};
// Resources that are tied to a particular post process
Microsoft::WRL::ComPtr<ID3D11RenderTargetView> ppRTV; // For rendering
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ppSRV; // For sampling

static void SHADOW_WORK(Light l)
{
	D3D11_TEXTURE2D_DESC shadowDesc{};
	shadowDesc.Width = SHADOW_MAP_RESOLUTION;
	shadowDesc.Height = SHADOW_MAP_RESOLUTION;
	shadowDesc.ArraySize = 1;
	shadowDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
	shadowDesc.CPUAccessFlags = 0;
	shadowDesc.Format = DXGI_FORMAT_R32_TYPELESS;
	shadowDesc.MipLevels = 1;
	shadowDesc.MiscFlags = 0;
	shadowDesc.SampleDesc.Count = 1;
	shadowDesc.SampleDesc.Quality = 0;
	shadowDesc.Usage = D3D11_USAGE_DEFAULT;
	Graphics::Device->CreateTexture2D(&shadowDesc, 0, shadowTexture.GetAddressOf());

	D3D11_RASTERIZER_DESC shadowRastDesc = {};
	shadowRastDesc.FillMode = D3D11_FILL_SOLID;
	shadowRastDesc.CullMode = D3D11_CULL_BACK;
	shadowRastDesc.DepthClipEnable = false; // Keep out-of-frustum objects!
	shadowRastDesc.DepthBias = 1000; // Min. precision units, not world units!
	shadowRastDesc.SlopeScaledDepthBias = 1.0f; // Bias more based on slope
	Graphics::Device->CreateRasterizerState(&shadowRastDesc, &shadowRasterizer);

	// Create the depth/stencil view
	D3D11_DEPTH_STENCIL_VIEW_DESC shadowDSDesc = {};
	shadowDSDesc.Format = DXGI_FORMAT_D32_FLOAT;
	shadowDSDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	shadowDSDesc.Texture2D.MipSlice = 0;
	Graphics::Device->CreateDepthStencilView(
		shadowTexture.Get(),
		&shadowDSDesc,
		shadowDSV.GetAddressOf());

	// Create the SRV for the shadow map
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_R32_FLOAT;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = 1;
	srvDesc.Texture2D.MostDetailedMip = 0;
	Graphics::Device->CreateShaderResourceView(
		shadowTexture.Get(),
		&srvDesc,
		Graphics::shadowSRV.GetAddressOf());

	XMVECTOR lightDirection = XMLoadFloat3(&l.Direction);
	XMMATRIX lightView = XMMatrixLookToLH(
		-lightDirection * 20,
		lightDirection,
		XMVectorSet(0, 1, 0, 0));
	XMStoreFloat4x4(&lightViewMatrix, lightView);

	auto lightProjectionSize = 20.0f;
	XMMATRIX lightProjection = XMMatrixOrthographicLH(
		lightProjectionSize,
		lightProjectionSize,
		1.0f,
		100.0f);
	XMStoreFloat4x4(&lightProjectionMatrix, lightProjection);

	D3D11_SAMPLER_DESC shadowSampDesc = {};
	shadowSampDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
	shadowSampDesc.ComparisonFunc = D3D11_COMPARISON_LESS;
	shadowSampDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSampDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSampDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSampDesc.BorderColor[0] = 1.0f; // Only need the first component
	Graphics::Device->CreateSamplerState(&shadowSampDesc, &Graphics::shadowSampler);
}

static void BLUR_WORK()
{
	// Describe the texture we're creating
	D3D11_TEXTURE2D_DESC textureDesc = {};
	textureDesc.Width = Window::Width();
	textureDesc.Height = Window::Height();
	textureDesc.ArraySize = 1;
	textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	textureDesc.CPUAccessFlags = 0;
	textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	textureDesc.MipLevels = 1;
	textureDesc.MiscFlags = 0;
	textureDesc.SampleDesc.Count = 1;
	textureDesc.SampleDesc.Quality = 0;
	textureDesc.Usage = D3D11_USAGE_DEFAULT;
	// Create the resource (no need to track it after the views are created below)
	Microsoft::WRL::ComPtr<ID3D11Texture2D> ppTexture;
	Graphics::Device->CreateTexture2D(&textureDesc, 0, ppTexture.GetAddressOf());

	// Create the Render Target View
	D3D11_RENDER_TARGET_VIEW_DESC rtvDesc = {};
	rtvDesc.Format = textureDesc.Format;
	rtvDesc.Texture2D.MipSlice = 0;
	rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
	Graphics::Device->CreateRenderTargetView(
		ppTexture.Get(),
		&rtvDesc,
		ppRTV.ReleaseAndGetAddressOf());
	// Create the Shader Resource View
	// By passing it a null description for the SRV, we
	// get a "default" SRV that has access to the entire resource
	Graphics::Device->CreateShaderResourceView(
		ppTexture.Get(),
		0,
		ppSRV.ReleaseAndGetAddressOf());
}

static ComPtr<ID3D11VertexShader> LoadVertexShader(const wchar_t* path, ComPtr<ID3DBlob>& blob)
{
	ComPtr<ID3D11VertexShader> vertexShader;
	D3DReadFileToBlob(FixPath(path).c_str(), blob.GetAddressOf());
	Graphics::Device->CreateVertexShader(
		blob->GetBufferPointer(),
		blob->GetBufferSize(),
		0,
		vertexShader.GetAddressOf()
	);

	return vertexShader;
}

static ComPtr<ID3D11PixelShader> LoadPixelShader(const wchar_t* path, ComPtr<ID3DBlob>& blob)
{
	ComPtr<ID3D11PixelShader> pixelShader;
	D3DReadFileToBlob(FixPath(path).c_str(), &blob);
	Graphics::Device->CreatePixelShader(
		blob->GetBufferPointer(),
		blob->GetBufferSize(),
		0,
		pixelShader.GetAddressOf()
	);

	return pixelShader;
}

// --------------------------------------------------------
// The constructor is called after the window and graphics API
// are initialized but before the game loop begins
// --------------------------------------------------------
Game::Game()
{
	Graphics::psData.ambiantColor = XMFLOAT3(0.15f, 0.15f, 0.3f);
	fogData.color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	fogData.startFog = 5.0f;
	fogData.fullFog = 20.0f;

	LoadShaders();

	// Create Samplers
	{
		SamplerCon::Create("generic")->
			AddrUVW(D3D11_TEXTURE_ADDRESS_WRAP)
			.Filter(D3D11_FILTER_ANISOTROPIC)
			.MaxAnisotropy(16)
			.MaxLOD(D3D11_FLOAT32_MAX)
			.CreateSamplerState();

		SamplerCon::Create("post-process")->
			AddrUVW(D3D11_TEXTURE_ADDRESS_CLAMP)
			.Filter(D3D11_FILTER_MIN_MAG_MIP_LINEAR)
			.MaxLOD(D3D11_FLOAT32_MAX)
			.CreateSamplerState();
	}

	Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	Graphics::Context->IASetInputLayout(inputLayout.Get());

	// ImGui
	{
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGui_ImplWin32_Init(Window::Handle());
		ImGui_ImplDX11_Init(DeviceAndContextGet);

		// Styles
#if defined(DARKMODE)
		ImGui::StyleColorsDark();
#elif defined(LIGHTMODE)
		ImGui::StyleColorsLight();
#endif
	}

	// Creation of constant buffer
	XMStoreFloat4x4(&Graphics::vsData.world, XMMatrixIdentity());
	Helpers::CreateConstantBufferHeap();

	// Materials
	{
		Material::Get("cobblestone")->
			SetShaders(pixelShader, vertexShader)
			.AddSampler("generic", 0)
			.StorePBRTextures(L"PBR/cobblestone", L".png");

		Material::CopyFrom("cobblestone", "bronze")->StorePBRTextures(L"PBR/bronze", L".png");
		Material::CopyFrom("cobblestone", "floor")->StorePBRTextures(L"PBR/floor", L".png");
		Material::CopyFrom("cobblestone", "paint")->StorePBRTextures(L"PBR/paint", L".png");
		Material::CopyFrom("cobblestone", "rough")->StorePBRTextures(L"PBR/rough", L".png");
		Material::CopyFrom("cobblestone", "scratched")->StorePBRTextures(L"PBR/scratched", L".png");
		Material::CopyFrom("cobblestone", "wood")->StorePBRTextures(L"PBR/wood", L".png");
	}

	// Geometry
	{
		Mesh::Create("cube", GetAssetPath(L"Meshes/cube.bobj"));
		Mesh::Create("cylinder", GetAssetPath(L"Meshes/cylinder.bobj"));
		Mesh::Create("helix", GetAssetPath(L"Meshes/helix.bobj"));
		Mesh::Create("sphere", GetAssetPath(L"Meshes/sphere.bobj"));
		Mesh::Create("torus", GetAssetPath(L"Meshes/torus.bobj"));
		Mesh::Create("quad", GetAssetPath(L"Meshes/quad.bobj"));
		Mesh::Create("quad_double_sided", GetAssetPath(L"Meshes/quad_double_sided.bobj"));

		ComPtr<ID3DBlob> skyVSBlob, skyPSBlob;
		Sky::MakeSky(Mesh::Get("cube"), SamplerCon::Fetch("generic")->Sampler(),
			LoadVertexShader(L"SkyVertexShader.cso", skyVSBlob),
			LoadPixelShader(L"SkyPixelShader.cso", skyPSBlob),
			MakeSkyPaths(L"Textures/Skies/Planet/"));
	}

	// Make the entities
	{
		GameEntity::Spawn("Floor", "quad", "wood")->
			MoveTo(0.0f, -2.0f, 0.0f)
			.UniformScaleBy(10.0f);

		GameEntity::Spawn("Ball", "sphere", "paint")->
			MoveToEntity("Floor")
			.MoveBy(2.0f, 4.0f, 0.0f);

		GameEntity::Spawn("Coil", "helix", "rough")->
			MoveToEntity("Floor")
			.MoveBy(0.0f, 4.0f, 0.0f);

		GameEntity::Spawn("Box", "cube", "wood")->
			MoveToEntity("Floor")
			.MoveBy(-2.0f, 4.0f, 0.0f);
	}
	
	// Make the cameras
	{
		Camera::Create("1", Window::AspectRatio(), XMFLOAT3(0, 0, -11));
	}

	// Make the light(s)
	{
		LightObject l0 = LightObject::Create("directional #1", LIGHT_TYPE_DIRECTIONAL)->
			SetDirection(1.0f, -2.0f, 0.2f)
			.SetColor(0.4f, 0.0f, 0.4f)
			.SetIntensity(2.0f);

		LightObject::Create("directional #2", l0)->
			SetDirection(4.0f, -0.5f, 2.0f)
			.SetColor(1.0f, 0.7f, 0.0f);

		LightObject::Create("directional #3", l0)->
			SetDirection(-3.0f, -0.5f, 6.0f)
			.SetColor(0.2f, 0.85f, 0.3f);

		LightObject::PlaceLightsInPS(Graphics::psData);
		SHADOW_WORK(l0);
	}

	BLUR_WORK();
}

Game::~Game()
{
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}


void Game::LoadShaders()
{
	ComPtr<ID3DBlob> vertexShaderBlob, pixelShaderBlob, shadowBlob, fullScreenBlob, blurBlob;
	vertexShader = LoadVertexShader(L"VertexShader.cso", vertexShaderBlob);
	pixelShader = LoadPixelShader(L"PixelShader.cso", pixelShaderBlob);
	shadowVS = LoadVertexShader(L"ShadowsVS.cso", shadowBlob);
	fullscreenVS = LoadVertexShader(L"FullScreenVS.cso", fullScreenBlob);
	blurPS = LoadPixelShader(L"PostProcessPS.cso", blurBlob);

	// Input layout stuff
	{
		D3D11_INPUT_ELEMENT_DESC inputElements[ 4 ] = {};

		// Set up the first element - a position, which is 3 float values
		inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;				// Most formats are described as color channels; really it just means "Three 32-bit floats"
		inputElements[0].SemanticName = "POSITION";							// This is "POSITION" - needs to match the semantics in our vertex shader input!
		inputElements[0].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;	// How far into the vertex is this?  Assume it's after the previous element

		inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;			
		inputElements[1].SemanticName = "TEXCOORD";
		inputElements[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		inputElements[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		inputElements[2].SemanticName = "NORMAL";
		inputElements[2].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		// Set up the fourth element - a tangent, which is 3 more float values
		inputElements[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		inputElements[3].SemanticName = "TANGENT";
		inputElements[3].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		// Create the input layout, verifying our description against actual shader code
		Graphics::Device->CreateInputLayout(
			inputElements,							// An array of descriptions
			4,										// How many elements in that array?
			vertexShaderBlob->GetBufferPointer(),	// Pointer to the code of a shader that uses this layout
			vertexShaderBlob->GetBufferSize(),		// Size of the shader code that uses this layout
			inputLayout.GetAddressOf());			// Address of the resulting ID3D11InputLayout pointer
	}
}

void Game::OnResize()
{
	Camera::UpdateAllCamerasProjMatrix();
	BLUR_WORK();
}

static void ImGuiUpdate(float deltaTime)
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

	// Determine new input capture
	Input::SetKeyboardCapture(io.WantCaptureKeyboard);
	Input::SetMouseCapture(io.WantCaptureMouse);

	// Show the demo window
	if (displayDemoPanel)
		ImGui::ShowDemoWindow();
}

static void BuildUI(float deltaTime)
{
	ImGui::Begin("Inspector"); {
		if (ImGui::CollapsingHeader("Post Processing")) {
			ImGui::Indent();
			ImGui::DragFloat("Blur", &blurRadius, 1.0f, 0.0f, 10.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Fog Start", &fogData.startFog, 1.0f, 0.0f, 100.0f);
			ImGui::DragFloat("Fog Full", &fogData.fullFog, 1.0f, 0.0f, 100.0f);
			fogData.fullFog = max(fogData.fullFog, fogData.startFog);
			ImGui::ColorEdit3("Fog Color", &fogData.color.x);
			ImGui::Unindent();
		}
		if (ImGui::CollapsingHeader("GameEntities")) {
			ImGui::Indent();
			GameEntity::InspectAll();
			ImGui::Unindent();
		}
		if (ImGui::CollapsingHeader("Cameras")) {
			ImGui::Indent();
			Camera::InspectAll();
			ImGui::Unindent();
		}
		if (ImGui::CollapsingHeader("Lighting")) {
			ImGui::Indent();
			LightObject::InspectAll();
			ImGui::Unindent();
		}
	} ImGui::End();;
}

// --------------------------------------------------------
// Update your game here - user input, move objects, AI, etc.
// --------------------------------------------------------
void Game::Update(float deltaTime, float totalTime)
{
	ImGuiUpdate(deltaTime);
#if defined(ENABLE_IMGUI) || defined(DEBUG)
	BuildUI( deltaTime );
#endif

	Camera::GetCurrentCamera()->Update(deltaTime);
	Graphics::psData.elaspedTime = totalTime;

	GameEntity::Get("Ball")->GetTransform()->
		SetPosition(4 * std::cos(totalTime), 2.0f + std::sin(totalTime), 3.9f * std::sin(totalTime))
		.SetRotation(0.0f, -totalTime * 5, 0.2f);

	GameEntity::Get("Box")->GetTransform()->
		SetPosition(10 * std::cos(totalTime * 0.7f), 1.2f + std::cos(totalTime * 0.7f), 9.5f * std::sin(totalTime * 0.7f))
		.SetRotation(0.0f, -totalTime * 2, 0.4f);

	GameEntity::Get("Coil")->GetTransform()->
		SetScale(
			std::abs(std::cos(totalTime * 9.0f)) * 0.5f + 0.5f,
			std::abs(std::sin(totalTime * 9.0f)) * 0.5f + 0.5f,
			std::abs(std::cos(totalTime * 9.0f)) * 0.5f + 0.5f);

	if (Input::KeyDown(VK_ESCAPE)) Window::Quit();
}

// --------------------------------------------------------
// Clear the screen, redraw everything, present to the user
// --------------------------------------------------------
void Game::Draw(float deltaTime, float totalTime)
{
	{
		// Clear the back buffer (erase what's on screen) and depth buffer
		Graphics::Context->ClearRenderTargetView(Graphics::BackBufferRTV.Get(), &Graphics::BackgroundColor.x);
		Graphics::Context->ClearDepthStencilView(Graphics::DepthBufferDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
		
		// Pre-Render
		Graphics::Context->ClearRenderTargetView(ppRTV.Get(), &Graphics::BackgroundColor.x);

		// Shadows
		Graphics::Context->ClearDepthStencilView(shadowDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
		ID3D11RenderTargetView* nullRTV{};
		Graphics::Context->OMSetRenderTargets(1, &nullRTV, shadowDSV.Get());
		Graphics::Context->PSSetShader(0, 0, 0);

		D3D11_VIEWPORT viewport{};
		viewport.Width = (float)SHADOW_MAP_RESOLUTION;
		viewport.Height = (float)SHADOW_MAP_RESOLUTION;
		viewport.MaxDepth = 1.0f;
		Graphics::Context->RSSetViewports(1, &viewport);
		Graphics::Context->VSSetShader(shadowVS.Get(), 0, 0);

		struct ShadowVSData
		{
			DirectX::XMFLOAT4X4 world;
			DirectX::XMFLOAT4X4 view;
			DirectX::XMFLOAT4X4 proj;
		};

		ShadowVSData vsData{};
		vsData.view = lightViewMatrix;
		vsData.proj = lightProjectionMatrix;
		Graphics::vsData.lightView = lightViewMatrix;
		Graphics::vsData.lightProjection = lightProjectionMatrix;

		Graphics::Context->RSSetState(shadowRasterizer.Get());
		
		GameEntity::IterateOverActive([&vsData](std::shared_ptr<GameEntity> entity) -> void {
			vsData.world = entity->GetTransform()->GetWorldMatrix();
			Helpers::FillAndBindNextConstantBuffer(&vsData, sizeof(vsData), D3D11_VERTEX_SHADER, 0); // Shortened for space
			entity->Draw();
		});

		viewport.Width = (float)Window::Width();
		viewport.Height = (float)Window::Height();
		Graphics::Context->RSSetViewports(1, &viewport);
		Graphics::Context->OMSetRenderTargets(
			1,
			ppRTV.GetAddressOf(),
			Graphics::DepthBufferDSV.Get());

		Graphics::Context->RSSetState(0);
	}

	Graphics::vsData.view = Camera::GetCurrentCamera()->GetViewMatrix();
	Graphics::vsData.projection = Camera::GetCurrentCamera()->GetProjectionMatrix();
	Graphics::psData.cameraPosition = Camera::GetCurrentCamera()->GetTransform().GetPosition();

	LightObject::PlaceLightsInPS(Graphics::psData);
	Helpers::FillAndBindNextConstantBuffer(&fogData, sizeof(fogData), D3D11_PIXEL_SHADER, 1);
	GameEntity::DrawEntities(Graphics::vsData, Graphics::psData);

	// End of Frame
	{
		// Sky
		SkyVSData skyData = {};
		skyData.view = Camera::GetCurrentCamera()->GetViewMatrix();
		skyData.projection = Camera::GetCurrentCamera()->GetProjectionMatrix();
		Helpers::FillAndBindNextConstantBuffer(&skyData, sizeof(skyData), D3D11_VERTEX_SHADER, 0);
		Sky::GetInstance()->Draw();

		// Post Render
		{
			Graphics::ppData.blurRadius = (int)blurRadius;
			Graphics::ppData.pixelWidth = 1.0f / Window::Width();
			Graphics::ppData.pixelHeight = 1.0f / Window::Height();
			Helpers::FillAndBindNextConstantBuffer(&Graphics::ppData, sizeof(Graphics::ppData), D3D11_PIXEL_SHADER, 0);

			Graphics::Context->OMSetRenderTargets(1, Graphics::BackBufferRTV.GetAddressOf(), 0);
			// Activate shaders and bind resources
			Graphics::Context->VSSetShader(fullscreenVS.Get(), 0, 0);
			Graphics::Context->PSSetShader(blurPS.Get(), 0, 0);
			Graphics::Context->PSSetShaderResources(0, 1, ppSRV.GetAddressOf());
			Graphics::Context->PSSetSamplers(0, 1, SamplerCon::Fetch("post-process")->Sampler().GetAddressOf());
			Graphics::Context->Draw(3, 0); // Draw exactly 3 vertices (one triangle)
		}

		// ImGui Drawing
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

		std::array<ID3D11ShaderResourceView*, 128> shaderCleaner{};
		Graphics::Context->PSSetShaderResources(0, 128, &shaderCleaner[0]);
	}
}