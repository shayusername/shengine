#include "../include/engine/game_object.h"

namespace
{
	// flat shapes get a little thickness so they can be touched at all
	constexpr float kMinHalfThickness = 0.025f;
}

namespace sh
{
	GameObject::GameObject(std::shared_ptr<const Mesh> mesh, const Bounds& localBounds, ColliderShape shape, Transform t, Material m)
		: transform(std::move(t)), material(std::move(m)), m_mesh(std::move(mesh)), m_localBounds(localBounds), m_colliderShape(shape) {}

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
		physics.isTrigger = false;
	}

	void GameObject::makeStatic()
	{
		physics.enabled = true;
		physics.useGravity = false;
		physics.collisions = true;
		physics.isStatic = true;
		physics.isTrigger = false;
		physics.velocity = glm::vec3(0.f);
	}

	void GameObject::makeTrigger()
	{
		physics.enabled = true;
		physics.useGravity = false;
		physics.collisions = true;
		physics.isStatic = true;
		physics.isTrigger = true;
		physics.velocity = glm::vec3(0.f);
	}

	void GameObject::disablePhysics()
	{
		physics = Physics{};
	}

	void GameObject::addForce(const glm::vec3& force)
	{
		physics.force += force;
	}

	void GameObject::addImpulse(const glm::vec3& impulse)
	{
		if (!physics.isStatic)
			physics.velocity += impulse / std::max(physics.mass, 1e-4f);
	}

	Bounds GameObject::worldBounds() const
	{
		const glm::mat4 m = transform.matrix();

		Bounds result{ glm::vec3(std::numeric_limits<float>::max()), glm::vec3(std::numeric_limits<float>::lowest()) };

		// transform all 8 corners of the local box and take the box around them
		for (int i = 0; i < 8; ++i)
		{
			const glm::vec3 corner((i & 1) ? m_localBounds.max.x : m_localBounds.min.x,
				(i & 2) ? m_localBounds.max.y : m_localBounds.min.y,
				(i & 4) ? m_localBounds.max.z : m_localBounds.min.z);
			const glm::vec3 world = glm::vec3(m * glm::vec4(corner, 1.f));
			result.min = glm::min(result.min, world);
			result.max = glm::max(result.max, world);
		}
		return result;
	}

	Collider GameObject::collider() const
	{
		const glm::vec3 scale = glm::abs(transform.scale);

		Collider c;
		c.shape = m_colliderShape;
		c.centre = transform.position + transform.scale * m_localBounds.centre(); // position and scale only: no rotation

		if (m_colliderShape == ColliderShape::Sphere)
		{
			c.radius = 0.5f * m_localBounds.size().x * std::max({ scale.x, scale.y, scale.z });
			c.halfSize = glm::vec3(c.radius);
		}
		else
		{
			c.halfSize = glm::max(0.5f * m_localBounds.size() * scale, glm::vec3(kMinHalfThickness));
		}
		return c;
	}
}