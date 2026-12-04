#pragma once
#include <DirectXMath.h>
#include "Lights.h"

struct SkyVSData {
	DirectX::XMFLOAT4X4 view;
	DirectX::XMFLOAT4X4 projection;
};

struct VertexShaderData {
	DirectX::XMFLOAT4X4 world;
	DirectX::XMFLOAT4X4 worldInvTranspose;
	DirectX::XMFLOAT4X4 view;
	DirectX::XMFLOAT4X4 projection;
	DirectX::XMFLOAT4X4 lightView;
	DirectX::XMFLOAT4X4 lightProjection;
};

struct PixelColorBuffer {
	Light light[5];
	DirectX::XMFLOAT4 color;
	DirectX::XMFLOAT2 uvScale;
	DirectX::XMFLOAT2 uvOffset;
	DirectX::XMFLOAT3 cameraPosition;
	float elaspedTime;
	DirectX::XMFLOAT3 ambiantColor;
};

struct PostProcessShaderData {
	int blurRadius;
	float pixelWidth;
	float pixelHeight;
};

struct FogData {
	DirectX::XMFLOAT4 color;
	float startFog;
	float fullFog;
};