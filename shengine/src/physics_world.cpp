#include "../include/engine/physics_world.h"

namespace
{
	using namespace sh;

	constexpr float kSlop = 0.002f;	// overlap we tolerate, so resting contacts stay in contact instead of flickering
	constexpr float kCorrection = 0.8f; // how much of the remaining overlap is pushed out per step
	constexpr float kRestSpeed = 1.f; // impacts slower than this (m/s) don't bounce
	constexpr float kGroundNormalY = 0.7f; // surfaces within about 45 degrees of flat count as ground

	// terrain is always immovable
	bool isImmovable(const GameObject& o) { return o.physics.isStatic || o.colliderShape() == ColliderShape::Heightfield; }
	float inverseMass(const GameObject& o) { return isImmovable(o) ? 0.f : 1.f / std::max(o.physics.mass, 1e-4f); }
	glm::vec3 velocityOf(const GameObject& o) { return isImmovable(o) ? glm::vec3(0.f) : o.physics.velocity; }
	bool canCollide(const GameObject& o) { return o.physics.enabled && o.physics.collisions; }

	struct SimulationScope
	{
		bool& flag;
		explicit SimulationScope(bool& f) : flag(f) { flag = true; }
		~SimulationScope() { flag = false; }
	};

	struct Overlap
	{
		glm::vec3 normal{ 0.f, 1.f, 0.f };
		float depth = 0.f;
	};

	bool aabbOverlap(const Collider& a, const Collider& b)
	{
		const glm::vec3 distance = glm::abs(a.centre - b.centre);
		const glm::vec3 reach = a.halfSize + b.halfSize;
		return distance.x < reach.x && distance.y < reach.y && distance.z < reach.z;
	}

	bool sphereSphere(const Collider& a, const Collider& b, Overlap& out)
	{
		const glm::vec3 d = a.centre - b.centre;
		const float reach = a.radius + b.radius;
		const float dist2 = glm::dot(d, d);
		if (dist2 >= reach * reach) return false;

		const float dist = std::sqrt(dist2);
		out.normal = dist > 1e-6f ? d / dist : glm::vec3(0.f, 1.f, 0.f);
		out.depth = reach - dist;
		return true;
	}

	bool boxBox(const Collider& a, const Collider& b, Overlap& out)
	{
		const glm::vec3 d = a.centre - b.centre;
		const glm::vec3 overlap = (a.halfSize + b.halfSize) - glm::abs(d);
		if (overlap.x <= 0.f || overlap.y <= 0.f || overlap.z <= 0.f) return false;

		// leave through the axis with the least overlap
		int axis = 0;
		if (overlap.y < overlap[axis]) axis = 1;
		if (overlap.z < overlap[axis]) axis = 2;

		out.normal = glm::vec3(0.f);
		out.normal[axis] = d[axis] < 0.f ? -1.f : 1.f;
		out.depth = overlap[axis];
		return true;
	}

	// the sphere is A, the box is B
	bool sphereBox(const Collider& sphere, const Collider& box, Overlap& out)
	{
		const glm::vec3 local = sphere.centre - box.centre;
		const glm::vec3 closest = glm::clamp(local, -box.halfSize, box.halfSize);
		const glm::vec3 diff = local - closest;
		const float dist2 = glm::dot(diff, diff);
		if (dist2 >= sphere.radius * sphere.radius) return false;

		if (dist2 > 1e-10f)
		{
			const float dist = std::sqrt(dist2);
			out.normal = diff / dist;
			out.depth = sphere.radius - dist;
		}
		else
		{
			// the centre is inside the box: leave through the nearest face
			const glm::vec3 gap = box.halfSize - glm::abs(local);
			int axis = 0;
			if (gap.y < gap[axis]) axis = 1;
			if (gap.z < gap[axis]) axis = 2;

			out.normal = glm::vec3(0.f);
			out.normal[axis] = local[axis] < 0.f ? -1.f : 1.f;
			out.depth = sphere.radius + gap[axis];
		}
		return true;
	}

	// the sphere is A, the terrain is B
	bool sphereTerrain(const Collider& sphere, const GameObject& terrain, Overlap& out)
	{
		SurfaceSample surface;
		if (!terrain.sampleSurface(sphere.centre.x, sphere.centre.z, surface)) return false;

		// how far the centre is above the surface, measured along the surface's own normal
		const glm::vec3 point(sphere.centre.x, surface.height, sphere.centre.z);
		const float distance = glm::dot(sphere.centre - point, surface.normal);
		if (distance >= sphere.radius) return false;

		out.normal = surface.normal;
		out.depth = sphere.radius - distance;
		return true;
	}

	bool boxTerrain(const Collider& box, const GameObject& terrain, Overlap& out)
	{
		const float bottom = box.centre.y - box.halfSize.y;
		const glm::vec2 offsets[5] = { {-1.f, -1.f}, {1.f, -1.f}, {-1.f, 1.f}, {1.f, 1.f}, {0.f, 0.f} };

		float deepest = 0.f;
		for (const glm::vec2& o : offsets)
		{
			SurfaceSample surface;
			if (!terrain.sampleSurface(box.centre.x + o.x * box.halfSize.x, box.centre.z + o.y * box.halfSize.z, surface)) continue;
			deepest = std::max(deepest, surface.height - bottom);
		}
		if (deepest <= 0.f) return false;

		out.normal = glm::vec3(0.f, 1.f, 0.f);
		out.depth = deepest;
		return true;
	}

	// picks the right test for the two shapes, the normal always points from b towards a
	bool detect(const GameObject& a, const Collider& ca, const GameObject& b, const Collider& cb, Overlap& out)
	{
		using Shape = ColliderShape;

		if (ca.shape == Shape::Heightfield && cb.shape == Shape::Heightfield) return false;

		if (ca.shape == Shape::Heightfield)	// swap so the terrain is B, then flip the result
		{
			Overlap swapped;
			if (!detect(b, cb, a, ca, swapped)) return false;
			out.normal = -swapped.normal;
			out.depth = swapped.depth;
			return true;
		}
		if (cb.shape == Shape::Heightfield) return ca.shape == Shape::Sphere ? sphereTerrain(ca, b, out) : boxTerrain(ca, b, out);

		if (ca.shape == Shape::Sphere && cb.shape == Shape::Sphere) return sphereSphere(ca, cb, out);
		if (ca.shape == Shape::Sphere) return sphereBox(ca, cb, out);
		if (cb.shape == Shape::Sphere)
		{
			Overlap swapped;
			if (!sphereBox(cb, ca, swapped)) return false;
			out.normal = -swapped.normal;
			out.depth = swapped.depth;
			return true;
		}
		return boxBox(ca, cb, out);
	}

	struct Contact
	{
		GameObject* a = nullptr;
		GameObject* b = nullptr;
		glm::vec3 normal{ 0.f };// from b towards a
		float depth = 0.f;
		glm::vec3 relativeVelocity{ 0.f }; // a minus b, measured before any response
		bool trigger = false;
	};

	// bounce and friction, as velocity changes along and across the contact normal
	void resolveVelocity(const Contact& c)
	{
		GameObject& a = *c.a;
		GameObject& b = *c.b;
		const float invA = inverseMass(a);
		const float invB = inverseMass(b);
		const float invSum = invA + invB;
		if (invSum <= 0.f) return;

		const glm::vec3 relative = velocityOf(a) - velocityOf(b);
		const float approach = glm::dot(relative, c.normal);
		if (approach >= 0.f) return; // already moving apart

		// the bouncier object wins, slow impacts don't bounce at all, which stops resting objects from buzzing
		const float bounce = std::abs(approach) > kRestSpeed ? std::max(a.physics.bounciness, b.physics.bounciness) : 0.f;
		const float j = -(1.f + bounce) * approach / invSum;
		const glm::vec3 impulse = j * c.normal;

		if (invA > 0.f) a.physics.velocity += impulse * invA;
		if (invB > 0.f) b.physics.velocity -= impulse * invB;

		// friction acts along the sliding direction, and can never be stronger than mu * the normal impulse
		const glm::vec3 after = (velocityOf(a)) - (velocityOf(b));
		glm::vec3 tangent = after - glm::dot(after, c.normal) * c.normal;
		const float slide = glm::length(tangent);
		if (slide > 1e-5f)
		{
			tangent /= slide;
			const float mu = std::sqrt(a.physics.friction * b.physics.friction);
			const float jt = std::max(-slide / invSum, -mu * j);
			if (invA > 0.f) a.physics.velocity += tangent * (jt * invA);
			if (invB > 0.f) b.physics.velocity -= tangent * (jt * invB);
		}
	}

	// pushes the two objects apart (the lighter one moves further), leaving a sliver of overlap
	void correctPosition(const Contact& c)
	{
		const float invA = inverseMass(*c.a);
		const float invB = inverseMass(*c.b);
		const float invSum = invA + invB;
		if (invSum <= 0.f) return;

		const float amount = std::max(c.depth - kSlop, 0.f) * kCorrection / invSum;
		c.a->transform.position += c.normal * (amount * invA);
		c.b->transform.position -= c.normal * (amount * invB);
	}

	enum class Phase { Enter, Stay, Exit };

	struct Event
	{
		GameObject* self;
		Collision collision;
		Phase phase;
		bool trigger;
	};

	void fire(const Event& e)
	{
		GameObject& o = *e.self;
		const CollisionCallback* callback;

		if (e.trigger) callback = e.phase == Phase::Enter ? &o.onTriggerEnter : e.phase == Phase::Stay ? &o.onTriggerStay : &o.onTriggerExit;
		else callback = e.phase == Phase::Enter ? &o.onCollisionEnter : e.phase == Phase::Stay ? &o.onCollisionStay : &o.onCollisionExit;
		if (*callback) (*callback)(o, e.collision);
	}

	std::pair<GameObject*, GameObject*> pairKey(GameObject* a, GameObject* b) { return std::less<GameObject*>()(a, b) ? std::make_pair(a, b) : std::make_pair(b, a); }
}

namespace sh
{
	void PhysicsWorld::add(GameObject& object) { if (std::find(m_objects.begin(), m_objects.end(), &object) == m_objects.end()) m_objects.push_back(&object); }

	void PhysicsWorld::remove(GameObject& object)
	{
		m_pendingRemoval.push_back(&object);
		if (!m_stepping) flushRemovals(); // during a step it waits until the step is done
	}

	void PhysicsWorld::flushRemovals()
	{
		for (GameObject* doomed : m_pendingRemoval)
		{
			m_objects.erase(std::remove(m_objects.begin(), m_objects.end(), doomed), m_objects.end());
			// forget its contacts, so nothing is mistaken for it if the memory gets reused
			for (auto it = m_activePairs.begin(); it != m_activePairs.end();) it = (it->first.first == doomed || it->first.second == doomed) ? m_activePairs.erase(it) : std::next(it);
			m_owned.erase(std::remove_if(m_owned.begin(), m_owned.end(), [doomed](const std::unique_ptr<GameObject>& o) { return o.get() == doomed; }), m_owned.end());
		}
		m_pendingRemoval.clear();
	}

	void PhysicsWorld::clear()
	{
		m_objects.clear();
		m_owned.clear();
		m_pendingRemoval.clear();
		m_activePairs.clear();
		m_accumulator = 0.f;
	}

	void PhysicsWorld::step(float frameDt)
	{
		frameDt = std::clamp(frameDt, 0.f, fixedTimeStep * static_cast<float>(maxStepsPerFrame));

		applyForces(frameDt);

		m_accumulator += frameDt;
		while (m_accumulator >= fixedTimeStep)
		{
			simulate(fixedTimeStep);
			m_accumulator -= fixedTimeStep;
		}
	}

	// forces added by the game this frame become velocity once per frame
	void PhysicsWorld::applyForces(float dt)
	{
		for (GameObject* o : m_objects)
		{
			Physics& p = o->physics;
			if (p.force == glm::vec3(0.f)) continue;

			if (p.enabled && !isImmovable(*o)) p.velocity += p.force / std::max(p.mass, 1e-4f) * dt;
			p.force = glm::vec3(0.f);
		}
	}

	void PhysicsWorld::simulate(float dt)
	{
		SimulationScope scope(m_stepping);

		// 1. move everything that can move
		for (GameObject* o : m_objects)
		{
			Physics& p = o->physics;
			p.grounded = false;	// worked out again below from this step's contacts
			if (!p.enabled || isImmovable(*o)) continue;

			if (p.useGravity) p.velocity += gravity * dt;
			if (p.drag > 0.f) p.velocity /= 1.f + p.drag * dt;
			o->transform.position += p.velocity * dt;
		}

		// 2. find every touching pair: a cheap box test first, then the exact test for the two shapes
		const size_t count = m_objects.size();
		std::vector<Collider> colliders;
		colliders.reserve(count);
		for (const GameObject* o : m_objects) colliders.push_back(o->collider());

		std::vector<Contact> contacts;
		for (size_t i = 0; i < count; ++i)
		{
			GameObject& a = *m_objects[i];
			if (!canCollide(a)) continue;

			for (size_t j = i + 1; j < count; ++j)
			{
				GameObject& b = *m_objects[j];
				if (!canCollide(b)) continue;
				if (isImmovable(a) && isImmovable(b)) continue;	// two fixed things never matter to each other
				if (!(a.physics.layer & b.physics.mask) || !(b.physics.layer & a.physics.mask)) continue;
				if (!aabbOverlap(colliders[i], colliders[j])) continue;

				Overlap overlap;
				if (!detect(a, colliders[i], b, colliders[j], overlap)) continue;

				Contact c;
				c.a = &a;
				c.b = &b;
				c.normal = overlap.normal;
				c.depth = overlap.depth;
				c.relativeVelocity = velocityOf(a) - velocityOf(b);	// recorded before the response changes it
				c.trigger = a.physics.isTrigger || b.physics.isTrigger;
				contacts.push_back(c);
			}
		}

		// 3. respond to the solid ones (triggers only report)
		for (int i = 0; i < solverIterations; ++i) for (const Contact& c : contacts) if (!c.trigger) resolveVelocity(c);
		for (const Contact& c : contacts) if (!c.trigger) correctPosition(c);

		// 4. who is standing on something?
		for (const Contact& c : contacts)
		{
			if (c.trigger) continue;
			if (c.normal.y > kGroundNormalY) c.a->physics.grounded = true;
			if (c.normal.y < -kGroundNormalY) c.b->physics.grounded = true;
		}

		// 5. work out state by comparing with last step's touching pairs
		std::vector<Event> events;
		std::map<Pair, bool> touching;

		for (const Contact& c : contacts)
		{
			const Pair key = pairKey(c.a, c.b);
			touching[key] = c.trigger;

			const Phase phase = m_activePairs.count(key) ? Phase::Stay : Phase::Enter;
			const float impact = std::abs(glm::dot(c.relativeVelocity, c.normal));

			// each object is told about the other, with the normal pointing the way *it* gets pushed
			events.push_back({ c.a, Collision{ c.b, c.normal, c.depth, c.relativeVelocity, impact }, phase, c.trigger });
			events.push_back({ c.b, Collision{ c.a, -c.normal, c.depth, -c.relativeVelocity, impact }, phase, c.trigger });
		}

		for (const auto& [key, wasTrigger] : m_activePairs)
		{
			if (touching.count(key)) continue;
			events.push_back({ key.first,  Collision{ key.second, glm::vec3(0.f), 0.f, glm::vec3(0.f), 0.f }, Phase::Exit, wasTrigger });
			events.push_back({ key.second, Collision{ key.first,  glm::vec3(0.f), 0.f, glm::vec3(0.f), 0.f }, Phase::Exit, wasTrigger });
		}
		m_activePairs = std::move(touching);

		// everything above is finished, so callbacks are free to change the world (removal waits for step 6)
		for (const Event& e : events) fire(e);

		// 6. apply the removals that callbacks asked for
		flushRemovals();
	}
}