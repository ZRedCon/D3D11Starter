#include "Material.h"

std::shared_ptr<Material> Material::CopyFrom(std::string otherName, std::string newName)
{
	if (!Has(otherName)) return nullptr;
	auto other = Get(otherName);
	auto copy = Create(
		newName, 
		other->tint, 
		other->vertexShader, 
		other->pixelShader);
	copy->textureSRVs = other->textureSRVs;
	copy->samplers = other->samplers;
	copy->uvScale = other->uvScale;
	copy->uvOffset = other->uvOffset;
	return copy;
}

Material::Material(std::string name, XMFLOAT4 startTint, ComPtr<ID3D11VertexShader> startVertexShader, ComPtr<ID3D11PixelShader> startPixelShader)
{
	this->name = name;
	tint = startTint;
	vertexShader = startVertexShader;
	pixelShader = startPixelShader;
}

Material::Material(std::string name, XMFLOAT3 startTint, ComPtr<ID3D11VertexShader> startVertexShader, ComPtr<ID3D11PixelShader> startPixelShader) :
	Material(name, XMFLOAT4(startTint.x, startTint.y, startTint.z, 1.0f), startVertexShader, startPixelShader) {}

Material::Material(std::string name, ComPtr<ID3D11VertexShader> startVertexShader, ComPtr<ID3D11PixelShader> startPixelShader) :
	Material(name, XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), startVertexShader, startPixelShader) {}

Material::Material(std::string name) :
	Material(name, XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), nullptr, nullptr) {}

Material& Material::StorePBRTextures(SRVPtr albedo, SRVPtr normal, SRVPtr roughness, SRVPtr metallic)
{
	AddTextureSRV(0, albedo);
	AddTextureSRV(1, normal);
	AddTextureSRV(2, roughness);
	return AddTextureSRV(3, metallic);
}

Material& Material::StorePBRTextures(
	const std::wstring prefix, const std::wstring suffix,
	const std::wstring albedo, const std::wstring normal, 
	const std::wstring roughness, const std::wstring metal)
{
	return StorePBRTextures(
		Texture2D("albedo", prefix + albedo + suffix),
		Texture2D("normal", prefix + normal + suffix),
		Texture2D("roughness", prefix + roughness + suffix),
		Texture2D("metal", prefix + metal + suffix));
}

Material& Material::AddTextureSRVAndSampler(unsigned int slot, SRVPtr srv, ComPtr<ID3D11SamplerState> sampler)
{
	AddTextureSRV(slot, srv);
	AddSampler(slot, sampler);
	return *this;
}

Material& Material::AddTextureSRVAndSampler(unsigned int slot, SRVPtr srv, std::string samplerName)
{
	return AddTextureSRVAndSampler(slot, srv, SamplerCon::Fetch(samplerName)->Sampler());
}

Material& Material::AddTextureSRV(unsigned int slot, SRVPtr srv)
{
	textureSRVs[ slot ] = srv;
	return *this;
}

Material& Material::AddSampler(unsigned int slot, ComPtr<ID3D11SamplerState> sampler)
{
	samplers[ slot ] = sampler;
	return *this;
}

Material& Material::AddSampler(std::string samplerName, unsigned int slot)
{ 
	return AddSampler(slot, SamplerCon::Fetch(samplerName)->Sampler());
}

void Material::BindTexturesAndSamplers()
{
	for (int i = 0; i < textureSRVs.size(); i++)
		Graphics::Context->PSSetShaderResources(i, 1, textureSRVs[ i ].GetAddressOf());

	for (int i = 0; i < samplers.size(); i++)
		Graphics::Context->PSSetSamplers(i, 1, samplers[ i ].GetAddressOf());
}

XMFLOAT2 Material::GetUVScale() const { return uvScale; }
XMFLOAT2 Material::GetUVOffset() const { return uvOffset; }
XMFLOAT4 Material::GetTint() const { return tint; }
ComPtr<ID3D11VertexShader> Material::GetVertexShader() const { return vertexShader; }
ComPtr<ID3D11PixelShader> Material::GetPixelShader() const { return pixelShader; }

Material& Material::SetUVScale(XMFLOAT2 newScale)
{
	uvScale = newScale;
	return *this;
}

Material& Material::SetUVOffset(XMFLOAT2 newOffset)
{
	uvOffset = newOffset;
	return *this;
}

Material& Material::SetTint(XMFLOAT4 newTint)
{
	tint = newTint;
	return *this;
}

Material& Material::SetVertexShader(ComPtr<ID3D11VertexShader> newVertexShader)
{
	vertexShader = newVertexShader;
	return *this;
}

Material& Material::SetPixelShader(ComPtr<ID3D11PixelShader> newPixelShader)
{
	pixelShader = newPixelShader;
	return *this;
}

Material& Material::SetShaders(ComPtr<ID3D11PixelShader> newPixelShader, ComPtr<ID3D11VertexShader> newVertexShader)
{
	SetVertexShader(newVertexShader);
	return SetPixelShader(newPixelShader);
}

void Material::Inspector()
{
	if (ImGui::CollapsingHeader((name + " Material").c_str()))
	{
		ImGui::Indent();

		ImGui::ColorEdit4((name + " Tint").c_str(), &tint.x);
		ImGui::DragFloat2((name + " UV Sacle").c_str(), &uvScale.x, 0.05f);
		ImGui::DragFloat2((name + " UV Offset").c_str(), &uvOffset.x, 0.05f);

		if (ImGui::CollapsingHeader((name + " Textures").c_str()))
		{
			for (int i = 0; i < textureSRVs.size(); i++)
			{
				if (textureSRVs[i] == nullptr) break;
				ImGui::Image((void*)(textureSRVs[i].Get()), ImVec2(40.0f, 40.0f));
			}
		}

		ImGui::Unindent();
	}
}
