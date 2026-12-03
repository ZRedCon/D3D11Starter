#pragma once
#include "Graphics.h"
#include "Inspectable.h"

class SamplerCon : public Registered<SamplerCon>
{
private:
	D3D11_SAMPLER_DESC sampDesc{};
	Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState = nullptr;
public:
	SamplerCon(std::string name);

	SamplerCon& AddrUVW(D3D11_TEXTURE_ADDRESS_MODE mode);
	SamplerCon& AddrUV(D3D11_TEXTURE_ADDRESS_MODE mode);
	SamplerCon& AddrU(D3D11_TEXTURE_ADDRESS_MODE mode);
	SamplerCon& AddrV(D3D11_TEXTURE_ADDRESS_MODE mode);
	SamplerCon& AddrW(D3D11_TEXTURE_ADDRESS_MODE mode);

	SamplerCon& Filter(D3D11_FILTER filter);
	SamplerCon& MipLODBias(float bias);
	SamplerCon& MaxAnisotropy(unsigned int max);
	SamplerCon& ComparisonFunc(D3D11_COMPARISON_FUNC function);
	SamplerCon& BorderColor(float r, float g, float b, float a);
	SamplerCon& BorderColor(float r, float g, float b);
	SamplerCon& BorderColor(float gray);
	SamplerCon& LOD(float min, float max);
	SamplerCon& MinLOD(float min);
	SamplerCon& MaxLOD(float max);

	void CreateSamplerState();
	Microsoft::WRL::ComPtr<ID3D11SamplerState> Sampler();

	void Inspector() override;
};