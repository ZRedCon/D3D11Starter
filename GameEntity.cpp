#include "GameEntity.h"

#pragma region Instanciators

std::shared_ptr<GameEntity> GameEntity::Spawn(std::string _name, std::shared_ptr<Mesh> startMesh, std::shared_ptr<Material> startMaterial)
{
	auto instance = std::make_shared<GameEntity>(_name, startMesh, startMaterial);
	Entities[_name] = instance;
	return instance;
}

std::shared_ptr<GameEntity> GameEntity::Spawn(std::string _name, std::string _meshName, std::string _materialName)
{
	auto instance = std::make_shared<GameEntity>(_name, Mesh::Get(_meshName), Material::Get(_materialName));
	Entities[_name] = instance;
	return instance;
}

GameEntity& GameEntity::MoveTo(float x, float y, float z)
{
	transform->SetPosition(x, y, z);
	return *this;
}

GameEntity& GameEntity::MoveToEntity(std::string otherName)
{
	transform->SetPosition(Entities.at(otherName)->GetTransform()->GetPosition());
	return *this;
}

GameEntity& GameEntity::MoveBy(float x, float y, float z)
{
	transform->MoveAbsolute(x,y,z);
	return *this;
}

GameEntity& GameEntity::UniformScaleBy(float factor)
{
	transform->SetScale(factor, factor, factor);
	return *this;
}

GameEntity& GameEntity::StartInactive()
{
	isActive = false;
	return *this;
}

std::shared_ptr<GameEntity> GameEntity::PopEntity(std::string _name)
{
	// Find the entity, remove them from the list, and return it
	auto it = Entities.find(_name);
	if (it == Entities.end()) return nullptr;

	auto entity = it->second;
	Entities.erase(_name);
	return entity;
}

void GameEntity::IterateOverActive(std::function<void(std::shared_ptr<GameEntity>)> func)
{
	for (const auto& [key, value] : Entities)
	{
		if (value->IsInactive()) continue;
		func(value);
	}
}

std::vector<std::shared_ptr<GameEntity>> GameEntity::GetInstances()
{
	std::vector<std::shared_ptr<GameEntity>> values;
	values.reserve(Entities.size());
	for (const auto& [key, value] : Entities)
		values.push_back(value);
	return values;
}
std::vector<std::shared_ptr<GameEntity>> GameEntity::GetActiveEntities()
{
	std::vector<std::shared_ptr<GameEntity>> values;
	values.reserve(Entities.size());
	for (const auto& [key, value] : Entities)
	{
		if (value->IsInactive()) continue;
		values.push_back(value);
	}
	return values;
}

std::shared_ptr<GameEntity> GameEntity::Get(std::string _name) { return Entities.at(_name); }

#pragma endregion

GameEntity::GameEntity(std::string _name, std::shared_ptr<Mesh> startMesh, std::shared_ptr<Material> startMaterial)
{
	name = _name;
	mesh = startMesh;
	material = startMaterial;
	transform = std::make_shared<Transform>(_name);
}

std::shared_ptr<Transform> GameEntity::GetTransform() { return transform; }
std::shared_ptr<Material> GameEntity::GetMaterial() { return material; }
std::shared_ptr<Mesh> GameEntity::GetMesh() { return mesh; }
void GameEntity::SetMaterial(std::shared_ptr<Material> newMaterial) { material = newMaterial; }
bool GameEntity::IsInactive() const { return !isActive; }

void GameEntity::DrawEntities(VertexShaderData& vsData, PixelColorBuffer& psData)
{
	for (const auto& [key, value] : Entities)
	{
		GameEntity& currentEntity = *value;
		if (currentEntity.IsInactive()) continue;

		Graphics::Context->VSSetShader(currentEntity.GetMaterial()->GetVertexShader().Get(), 0, 0);
		Graphics::Context->PSSetShader(currentEntity.GetMaterial()->GetPixelShader().Get(), 0, 0);

		vsData.world = currentEntity.GetTransform()->GetWorldMatrix();
		vsData.worldInvTranspose = currentEntity.GetTransform()->GetWorldInverseTransposeMatrix();
		Helpers::FillAndBindNextConstantBuffer(&vsData, sizeof(vsData), D3D11_VERTEX_SHADER, 0);

		psData.color = currentEntity.GetMaterial()->GetTint();
		psData.uvScale = currentEntity.GetMaterial()->GetUVScale();
		psData.uvOffset = currentEntity.GetMaterial()->GetUVOffset();
		Helpers::FillAndBindNextConstantBuffer(&psData, sizeof(psData), D3D11_PIXEL_SHADER, 0);

		currentEntity.GetMaterial()->BindTexturesAndSamplers();
		Graphics::Context->PSSetShaderResources(4, 1, Graphics::shadowSRV.GetAddressOf());
		Graphics::Context->PSSetSamplers(1, 1, Graphics::shadowSampler.GetAddressOf());
		currentEntity.Draw();
	}
}

void GameEntity::Draw() { mesh->Draw(); }
void GameEntity::InspectAll() { for (const auto& [key, value] : Entities) value->Inspector(); }

void GameEntity::Inspector()
{
	if (ImGui::CollapsingHeader(("Entity " + name + ":").c_str()))
	{
		ImGui::PushID(this);
		ImGui::Indent();
		transform->Inspector();
		mesh->Inspector();
		material->Inspector();
		ImGui::Unindent();
		ImGui::PopID();
	}
}
