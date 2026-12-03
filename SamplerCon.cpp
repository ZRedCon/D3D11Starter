#include "SamplerCon.h"

SamplerCon::SamplerCon(std::string name)
{
	this->name = name;
}

SamplerCon& SamplerCon::AddrUVW(D3D11_TEXTURE_ADDRESS_MODE mode)
{
	sampDesc.AddressU = mode;
	sampDesc.AddressV = mode;
	sampDesc.AddressW = mode;
	return *this;
}
SamplerCon& SamplerCon::AddrUV(D3D11_TEXTURE_ADDRESS_MODE mode)
{
	sampDesc.AddressU = mode;
	sampDesc.AddressV = mode;
	return *this;
}
SamplerCon& SamplerCon::AddrU(D3D11_TEXTURE_ADDRESS_MODE mode)
{
	sampDesc.AddressU = mode;
	return *this;
}
SamplerCon& SamplerCon::AddrV(D3D11_TEXTURE_ADDRESS_MODE mode)
{
	sampDesc.AddressV = mode;
	return *this;
}
SamplerCon& SamplerCon::AddrW(D3D11_TEXTURE_ADDRESS_MODE mode)
{
	sampDesc.AddressW = mode;
	return *this;
}

SamplerCon& SamplerCon::Filter(D3D11_FILTER filter)
{
	sampDesc.Filter = filter;
	return *this;
}

SamplerCon& SamplerCon::MipLODBias(float bias)
{
	sampDesc.MipLODBias = bias;
	return *this;
}
SamplerCon& SamplerCon::MaxAnisotropy(unsigned int max)
{
	sampDesc.MaxAnisotropy = max;
	return *this;
}
SamplerCon& SamplerCon::ComparisonFunc(D3D11_COMPARISON_FUNC function)
{
	sampDesc.ComparisonFunc = function;
	return *this;
}
SamplerCon& SamplerCon::BorderColor(float r, float g, float b, float a)
{
	sampDesc.BorderColor[0] = r;
	sampDesc.BorderColor[1] = g;
	sampDesc.BorderColor[2] = b;
	sampDesc.BorderColor[3] = a;
	return *this;
}
SamplerCon& SamplerCon::BorderColor(float r, float g, float b) { return BorderColor(r, g, b, 1.0); }
SamplerCon& SamplerCon::BorderColor(float gray) { return BorderColor(gray, gray, gray); }
SamplerCon& SamplerCon::LOD(float min, float max)
{
	sampDesc.MinLOD = min;
	sampDesc.MaxLOD = max;
	return *this;
}
SamplerCon& SamplerCon::MinLOD(float min)
{
	sampDesc.MinLOD = min;
	return *this;
}
SamplerCon& SamplerCon::MaxLOD(float max)
{
	sampDesc.MaxLOD = max;
	return *this;
}

void SamplerCon::CreateSamplerState()
{
	Graphics::Device->CreateSamplerState(&sampDesc, samplerState.GetAddressOf());
}

Microsoft::WRL::ComPtr<ID3D11SamplerState> SamplerCon::Sampler() { return samplerState; }

void SamplerCon::Inspector()
{

}
