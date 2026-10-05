#include "../include/engine/sphere.h"

namespace
{
	std::shared_ptr<const sh::Mesh> customMesh(int segments, int rings)
	{
		sh::MeshData data = sh::primitives::makeSphere(segments, rings);
		return std::make_shared<sh::Mesh>(std::move(data.vertices), std::move(data.indices));
	}

	const sh::Bounds kSphereBounds{ glm::vec3(-0.5f), glm::vec3(0.5f) };
}

namespace sh
{
	Sphere::Sphere(Transform t, Material m)
		: GameObject(primitives::sphere(), kSphereBounds, ColliderShape::Sphere, std::move(t), std::move(m)) {}

	Sphere::Sphere(int segments, int rings, Transform t, Material m)
		: GameObject(customMesh(segments, rings), kSphereBounds, ColliderShape::Sphere, std::move(t), std::move(m)) {}

	float Sphere::radius() const
	{
		const glm::vec3 s = glm::abs(transform.scale);
		return 0.5f * std::max({ s.x, s.y, s.z });
	}
}