#pragma once
#include <memory>
#include <glm/glm.hpp>
#include <algorithm>
#include <limits>

#include "material.h"
#include "mesh.h"
#include "transform.h"

namespace sh
{
	inline constexpr float kGravity = -9.81f;
	inline constexpr float kMaxPhysicsStep = 0.05f;

	// an axis aligned box
	struct Bounds
	{
		glm::vec3 min{ 0.f };
		glm::vec3 max{ 0.f };

		glm::vec3 centre() const { return (min + max) * 0.5f; }
		glm::vec3 size() const { return max - min; }
	};

	enum class ColliderShape { Box, Sphere, Triangle, Heightfield };

	// per object phyiscs state
	struct Physics
	{
		bool enabled = false;
		bool useGravity = true;
		bool collisions = true;
		bool isStatic = false;
		float mass = 1.f;
		glm::vec3 velocity{ 0.f };
	};

	class GameObject
	{
	public:
		Transform transform;
		Material material;
		bool visible = true;
		Physics physics;

		virtual ~GameObject() = default;

		// physics
		void enablePhysics(bool gravity = true, bool collisions = true);
		void makeStatic();
		void disablePhysics() { physics = Physics{}; }

		void update(float dt);

		// geometry
		const Mesh& mesh() const { return *m_mesh; }
		const Bounds& localBounds() const { return m_localBounds; }
		Bounds worldBounds() const;
		ColliderShape colliderShape() const { return m_colliderShape; }

	protected:
		GameObject(std::shared_ptr<const Mesh> mesh, const Bounds& localBounds, ColliderShape shape, Transform transform, Material material);

		GameObject(const GameObject&) = default;
		GameObject& operator=(const GameObject&) = default;
		GameObject(GameObject&&) noexcept = default;
		GameObject& operator=(GameObject&&) noexcept = default;

		void setGeometry(std::shared_ptr<const Mesh> mesh, const Bounds& localBounds);

	private:
		std::shared_ptr<const Mesh> m_mesh;
		Bounds m_localBounds;
		ColliderShape m_colliderShape;
	};
}