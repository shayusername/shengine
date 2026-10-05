#include "../include/engine/game_object.h"

namespace sh
{
	GameObject::GameObject(std::shared_ptr<const Mesh> mesh, const Bounds& localBounds, ColliderShape shape, Transform transform, Material material)
		: transform(std::move(transform)), material(std::move(material)), m_mesh(std::move(mesh)), m_localBounds(localBounds), m_colliderShape(shape) {}

	void GameObject::setGeometry(std::shared_ptr<const Mesh> mesh, const Bounds& localBounds)
	{
		m_mesh = std::move(mesh);
		m_localBounds = localBounds;
	}

	void GameObject::enablePhysics(bool gravity, bool collisions)
	{
		physics.enabled = true;
		physics.useGravity = gravity;
		physics.collisions = collisions;
		physics.isStatic = false;
	}

	void GameObject::makeStatic()
	{
		physics.enabled = true;
		physics.useGravity = false;
		physics.collisions = true;
		physics.isStatic = true;
		physics.velocity = glm::vec3(0.f);
	}

	void GameObject::update(float dt)
	{
		if (!physics.enabled || physics.isStatic) return;

		dt = std::min(dt, kMaxPhysicsStep);

		if (physics.useGravity) physics.velocity.y += kGravity * dt;
		transform.position += physics.velocity * dt;
	}

	Bounds GameObject::worldBounds() const
	{
		const glm::mat4 m = transform.matrix();

		Bounds result{ glm::vec3(std::numeric_limits<float>::max()), glm::vec3(std::numeric_limits<float>::lowest()) };

		// transform all 8 corners of the local box and take the box around them
		for (int i = 0; i < 8; ++i)
		{
			const glm::vec3 corner((i & 1) ? m_localBounds.max.x : m_localBounds.min.x, (i & 2) ? m_localBounds.max.y : m_localBounds.min.y, (i & 4) ? m_localBounds.max.z : m_localBounds.min.z);
			const glm::vec3 world = glm::vec3(m * glm::vec4(corner, 1.f));
			result.min = glm::min(result.min, world);
			result.max = glm::max(result.max, world);
		}
		return result;
	}
}