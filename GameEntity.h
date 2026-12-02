#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <functional>
#include "Transform.h"
#include "Mesh.h"
#include "Material.h"
#include "BufferStructs.h"

#include "Inspectable.h"
#include "Helpers.h"


class GameEntity : public Inspectable
{
private:
	inline static std::unordered_map<std::string, std::shared_ptr<GameEntity>> Entities;

	std::shared_ptr<Transform> transform;
	std::shared_ptr<Material> material;
	std::shared_ptr<Mesh> mesh;
	bool isActive = true;
public:

	static std::shared_ptr<GameEntity> Spawn(std::string _name, std::shared_ptr<Mesh> startMesh, std::shared_ptr<Material> startMaterial);
	static std::shared_ptr<GameEntity> Spawn(std::string _name, std::string _meshName, std::string _materialName);
	GameEntity& MoveTo(float x, float y, float z);
	GameEntity& MoveToEntity(std::string otherName);
	GameEntity& MoveBy(float x, float y, float z);
	GameEntity& UniformScaleBy(float factor);
	GameEntity& StartInactive();
	static std::shared_ptr<GameEntity> PopEntity(std::string _name);
	static void IterateOverActive(std::function<void(std::shared_ptr<GameEntity>)> func);
	static std::vector<std::shared_ptr<GameEntity>> GetInstances();
	static std::vector<std::shared_ptr<GameEntity>> GetActiveEntities();
	static std::shared_ptr<GameEntity> Get(std::string _name);

	GameEntity(std::string _name, std::shared_ptr<Mesh> startMesh, std::shared_ptr<Material> startMaterial);
	std::shared_ptr <Transform> GetTransform();
	std::shared_ptr<Material> GetMaterial();
	std::shared_ptr<Mesh> GetMesh();

	void SetMaterial(std::shared_ptr<Material> newMaterial);

	bool IsInactive() const;

	static void DrawEntities(VertexShaderData& vsData, PixelColorBuffer& psData);
	void Draw();

	static void InspectAll();
	void Inspector() override;
};
