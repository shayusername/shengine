#pragma once
#include <functional>
#include <memory>
#include <string>
#include <glm/glm.hpp>

#include "material.h"
#include "mesh.h"
#include "transform.h"

namespace sh
{
	class GameObject;

	struct Bounds
	{
		glm::vec3 min{ 0.f };
		glm::vec3 max{ 0.f };

		glm::vec3 centre() const { return (min + max) * 0.5f; }
		glm::vec3 size() const { return max - min; }
	};

	enum class ColliderShape { Box, Sphere, Heightfield };

	struct Collider
	{
		ColliderShape shape = ColliderShape::Box;
		glm::vec3 centre{ 0.f };
		glm::vec3 halfSize{ 0.f };
		float radius = 0.f;
	};

	struct SurfaceSample
	{
		float height = 0.f;
		glm::vec3 normal{ 0.f, 1.f, 0.f };
	};

	struct Physics
	{
		bool enabled = false; // master switch
		bool useGravity = true;
		bool collisions = true;	// takes part in collision detection (solid or trigger)
		bool isStatic = false; // never moved by the simulation (you can still move it yourself)
		bool isTrigger = false;	// detects overlaps and fires events, but nothing is pushed

		float mass = 1.f; // matters when two movable objects meet
		float bounciness = 0.f; // 0 = no bounce, 1 = perfect
		float friction = 0.5f; // the geometric mean of the two touching objects is used
		float drag = 0.f; // air resistance per second

		unsigned int layer = 1; // which group this object is in
		unsigned int mask = ~0u; // which groups it collides with

		glm::vec3 velocity{ 0.f };
		glm::vec3 force{ 0.f }; // accumulated by addForce(), consumed by the world each frame
		bool grounded = false; // set by the world: something solid is underneath

		glm::vec3 previousPosition{ 0.f };	// where the object was before the latest step
		glm::vec3 simulatedPosition{ 0.f };	// where the world last left it, so a move made by the game can be told apart
		float renderBlend = 1.f; // how far from previousPosition towards transform.position to draw
	};

	struct Collision
	{
		GameObject* other = nullptr;
		glm::vec3 normal{ 0.f }; // the direction the object is pushed out
		float penetration = 0.f;
		glm::vec3 relativeVelocity{ 0.f }; // self's velocity minus other's, just before impact
		float impactSpeed = 0.f; // how hard it hit
	};

	using CollisionCallback = std::function<void(GameObject& self, const Collision& collision)>;

	class GameObject
	{
	public:
		Transform transform;
		Material material;
		bool visible = true;
		std::string tag; // a label for your own logic
		Physics physics;

		// collision events, set them to your own lambdas
		CollisionCallback onCollisionEnter, onCollisionStay, onCollisionExit; // solid contacts
		CollisionCallback onTriggerEnter, onTriggerStay, onTriggerExit;	// when either object is a trigger

		virtual ~GameObject() = default;

		// one-call setups
		void enablePhysics(bool gravity = true, bool collisions = true); // a normal movable solid body
		void makeStatic(); // solid and immovable
		void makeTrigger();	// an invisible to physics zone
		void disablePhysics(); // back to a plain object

		void addForce(const glm::vec3& force); // push for this frame
		void addImpulse(const glm::vec3& impulse); // instant change of velocity, scaled by mass
		bool isGrounded() const { return physics.grounded; }

		// where to draw this object
		glm::vec3 renderPosition() const
		{
			if (transform.position != physics.simulatedPosition) return transform.position;
			if (physics.renderBlend >= 1.f) return transform.position;
			return physics.previousPosition + (transform.position - physics.previousPosition) * physics.renderBlend;
		}

		// geometry
		const Mesh& mesh() const { return *m_mesh; }
		const Bounds& localBounds() const { return m_localBounds; }	// in the object's own space
		Bounds worldBounds() const;	// the box around it after the full transform
		ColliderShape colliderShape() const { return m_colliderShape; }
		Collider collider() const; // the world-space collision shape

		// returns false if worldX, worldZ is off the surface.
		virtual bool sampleSurface(float worldX, float worldZ, SurfaceSample& out) const
		{
			(void)worldX; (void)worldZ; (void)out;
			return false;
		}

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