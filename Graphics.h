#pragma once

#include <Windows.h>
#include <d3d11_1.h>
#include <string>
#include <wrl/client.h>
#include <DirectXMath.h>
#include "BufferStructs.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace Graphics
{
	// --- GLOBAL VARS ---
	inline DirectX::XMFLOAT4 BackgroundColor = DirectX::XMFLOAT4(0.01f, 0.02f, 0.03f, 0.0f);
	inline VertexShaderData vsData;
	inline PixelColorBuffer psData;
	inline PostProcessShaderData ppData;
	inline Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shadowSRV;
	inline Microsoft::WRL::ComPtr<ID3D11SamplerState> shadowSampler;

	// Primary D3D11 API objects
	inline Microsoft::WRL::ComPtr<ID3D11Device1> Device;
	inline Microsoft::WRL::ComPtr<ID3D11DeviceContext1> Context;
	inline Microsoft::WRL::ComPtr<IDXGISwapChain> SwapChain;

	// Rendering buffers
	inline Microsoft::WRL::ComPtr<ID3D11RenderTargetView> BackBufferRTV;
	inline Microsoft::WRL::ComPtr<ID3D11DepthStencilView> DepthBufferDSV;

	// Debug Layer
	inline Microsoft::WRL::ComPtr<ID3D11InfoQueue> InfoQueue;

	// --- FUNCTIONS ---

	// Getters
	bool VsyncState();
	std::wstring APIName();

	// General functions
	HRESULT Initialize(unsigned int windowWidth, unsigned int windowHeight, HWND windowHandle, bool vsyncIfPossible);
	void ShutDown();
	void ResizeBuffers(unsigned int width, unsigned int height);

	// Debug Layer
	void PrintDebugMessages();
}