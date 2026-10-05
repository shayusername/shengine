#include "../include/engine/tri.h"

namespace
{
	std::shared_ptr<const sh::Mesh> customMesh(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
	{
		sh::MeshData data = sh::primitives::makeTri(a, b, c);
		return std::make_shared<sh::Mesh>(std::move(data.vertices), std::move(data.indices));
	}

	sh::Bounds boundsOf(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
	{
		return { glm::min(a, glm::min(b, c)), glm::max(a, glm::max(b, c)) };
	}
}

namespace sh
{
	Tri::Tri(Transform t, Material m)
		: GameObject(primitives::tri(), Bounds{ glm::vec3(-0.5f, -0.5f, 0.f), glm::vec3(0.5f, 0.5f, 0.f) }, ColliderShape::Triangle, std::move(t), std::move(m)) {}

	Tri::Tri(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, Transform t, Material m)
		: GameObject(customMesh(a, b, c), boundsOf(a, b, c), ColliderShape::Triangle, std::move(t), std::move(m)) {}
}