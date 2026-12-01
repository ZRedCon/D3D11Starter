#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include "Graphics.h"

// Needed for a helper function to load pre-compiled shader files
#pragma comment(lib, "d3dcompiler.lib")
#include <d3dcompiler.h>

#define RoundToMultiple(dataSize, intervalSize) (((dataSize) + (intervalSize) - 1) / (intervalSize) * (intervalSize))

class Helpers
{
public:
	static void FillAndBindNextConstantBuffer(const void* dataAddr, const int dataSize, D3D11_SHADER_TYPE shaderType, unsigned int registerSlot)
	{
		unsigned int reservationSize = RoundToMultiple(dataSize, 256);

		if (chHeapOffset + reservationSize > chHeapSize) chHeapOffset = 0;

		D3D11_MAPPED_SUBRESOURCE mappedBuffer = {};
		Graphics::Context->Map(constantBuffer.Get(), 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &mappedBuffer);

		void* uploadAddr = reinterpret_cast<void*>((UINT64)mappedBuffer.pData + chHeapOffset);
		memcpy(uploadAddr, dataAddr, dataSize);

		Graphics::Context->Unmap(constantBuffer.Get(), 0);

		// Calculate the binding offset and size as measured in 16-byte constants
		unsigned int firstConstant = chHeapOffset / 16;
		unsigned int numConstants = reservationSize / 16;

		switch (shaderType)
		{
		case D3D11_VERTEX_SHADER:
			Graphics::Context->VSSetConstantBuffers1(
				registerSlot,
				1,
				constantBuffer.GetAddressOf(),
				&firstConstant,
				&numConstants);
			break;
		case D3D11_PIXEL_SHADER:
			Graphics::Context->PSSetConstantBuffers1(
				registerSlot,
				1,
				constantBuffer.GetAddressOf(),
				&firstConstant,
				&numConstants);
			break;
		}

		chHeapOffset += reservationSize;
	}
};

