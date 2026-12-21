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
		glm::vec3 normal{ 0.f }; // from b towards a
		float depth = 0.f;
		glm::vec3 relativeVelocity{ 0.f }; // a minus b, measured before any response
		bool trigger = false;
		std::uint64_t order = 0;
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

	using Pair = std::pair<GameObject*, GameObject*>;

	struct ActivePair
	{
		Pair key;
		bool trigger;
	};

	// true if this list holds the pair
	bool hasPair(const std::vector<ActivePair>& sorted, const Pair& key)
	{
		const auto it = std::lower_bound(sorted.begin(), sorted.end(), key, [](const ActivePair& p, const Pair& k) { return p.key < k; });
		return it != sorted.end() && it->key == key;
	}

	// finds the pairs of objects whose boxes might overlap
	class Broadphase
	{
	public:
		void build(const std::vector<GameObject*>& objects, const std::vector<Collider>& colliders, float cellSize)
		{
			const size_t n = objects.size();
			m_state.assign(n, State::Skip);
			m_boxMin.resize(n);
			m_boxMax.resize(n);
			m_low.resize(n);
			m_high.resize(n);
			m_large.clear();
			m_sizes.clear();
			m_hasMovers = false;

			// the box of everything that takes part
			for (size_t i = 0; i < n; ++i)
			{
				if (!canCollide(*objects[i])) continue;

				const Collider& c = colliders[i];
				const float reach = std::max({ std::abs(c.centre.x), std::abs(c.centre.y), std::abs(c.centre.z), c.halfSize.x, c.halfSize.y, c.halfSize.z });
				const glm::vec3 pad(0.01f + 1e-5f * reach);
				const glm::vec3 low = c.centre - c.halfSize - pad;
				const glm::vec3 high = c.centre + c.halfSize + pad;
				if (glm::any(glm::isnan(low)) || glm::any(glm::isnan(high))) continue;

				const bool fixed = isImmovable(*objects[i]);
				m_boxMin[i] = low;
				m_boxMax[i] = high;
				m_state[i] = fixed ? State::GridFixed : State::GridMover;
				if (!fixed)
				{
					m_hasMovers = true;
					m_sizes.push_back(std::max({ high.x - low.x, high.y - low.y, high.z - low.z }));
				}
			}
			if (!m_hasMovers) return; // two fixed things never matter to each other

			// the cell size is about twice a typical moving object
			float cell = cellSize;
			if (!(cell > 0.f))
			{
				const auto middle = m_sizes.begin() + m_sizes.size() / 2;
				std::nth_element(m_sizes.begin(), middle, m_sizes.end());
				cell = *middle * 2.f;
			}
			cell = std::isfinite(cell) ? std::max(cell, 0.05f) : 1.f;
			const float inverse = 1.f / cell;

			// which cells each object covers
			size_t entries = 0;
			for (size_t i = 0; i < n; ++i)
			{
				if (m_state[i] == State::Skip) continue;

				glm::ivec3 low(0), high(0);
				double cells = 1.0;
				bool fits = true;
				for (int axis = 0; axis < 3 && fits; ++axis)
				{
					const float first = std::floor(m_boxMin[i][axis] * inverse);
					const float last = std::floor(m_boxMax[i][axis] * inverse);
					fits = first > -kFarthestCell && last < kFarthestCell;
					if (!fits) break;
					low[axis] = static_cast<int>(first);
					high[axis] = static_cast<int>(last);
					cells *= static_cast<double>(high[axis] - low[axis] + 1);
				}

				if (!fits || cells > kMaxCellsPerObject)
				{
					m_state[i] = m_state[i] == State::GridFixed ? State::LargeFixed : State::LargeMover;
					m_large.push_back(static_cast<std::uint32_t>(i));
					continue;
				}
				m_low[i] = low;
				m_high[i] = high;
				entries += static_cast<size_t>(cells);
			}

			// the grid itself
			size_t buckets = 16;
			while (buckets < entries * 2) buckets *= 2;
			m_mask = static_cast<std::uint32_t>(buckets - 1);
			m_head.assign(buckets, -1);
			m_next.resize(entries);
			m_entryObject.resize(entries);

			int entry = 0;
			for (size_t i = 0; i < n; ++i)
			{
				if (m_state[i] != State::GridMover && m_state[i] != State::GridFixed) continue;
				for (int z = m_low[i].z; z <= m_high[i].z; ++z)
					for (int y = m_low[i].y; y <= m_high[i].y; ++y)
						for (int x = m_low[i].x; x <= m_high[i].x; ++x)
						{
							const std::uint32_t bucket = bucketOf(x, y, z);
							m_entryObject[entry] = static_cast<std::uint32_t>(i);
							m_next[entry] = m_head[bucket];
							m_head[bucket] = entry++;
						}
			}
		}

		// calls found with i < j
		template <typename Found>
		void forEachCandidate(Found&& found)
		{
			if (!m_hasMovers) return;
			const size_t n = m_state.size();

			// small moving objects look in the cells they cover
			m_seen.assign(n, 0);
			std::uint32_t tag = 0;
			for (size_t i = 0; i < n; ++i)
			{
				if (m_state[i] != State::GridMover) continue;

				m_seen[i] = ++tag;	// an object is never paired with itself
				for (int z = m_low[i].z; z <= m_high[i].z; ++z)
					for (int y = m_low[i].y; y <= m_high[i].y; ++y)
						for (int x = m_low[i].x; x <= m_high[i].x; ++x)
							for (int e = m_head[bucketOf(x, y, z)]; e >= 0; e = m_next[e])
							{
								const std::uint32_t j = m_entryObject[e];
								if (m_seen[j] == tag) continue;
								m_seen[j] = tag;

								if (m_state[j] == State::GridMover && j < i) continue;	// two movers are reported from the lower one's side
								found(std::min<std::uint32_t>(static_cast<std::uint32_t>(i), j), std::max<std::uint32_t>(static_cast<std::uint32_t>(i), j));
							}
			}

			// larger objects are checked against everything
			for (const std::uint32_t big : m_large)
			{
				const bool bigFixed = isFixed(m_state[big]);
				for (std::uint32_t k = 0; k < n; ++k)
				{
					const State other = m_state[k];
					if (k == big || other == State::Skip) continue;
					if (bigFixed && isFixed(other)) continue;
					if ((other == State::LargeMover || other == State::LargeFixed) && k < big) continue;	// reported from k's side
					found(std::min(big, k), std::max(big, k));
				}
			}
		}

	private:
		enum class State : std::uint8_t { Skip, GridMover, GridFixed, LargeMover, LargeFixed };

		static constexpr float kFarthestCell = 1e8f;
		static constexpr double kMaxCellsPerObject = 64.0;

		static bool isFixed(State s) { return s == State::GridFixed || s == State::LargeFixed; }

		std::uint32_t bucketOf(int x, int y, int z) const
		{
			std::uint32_t h = (static_cast<std::uint32_t>(x) * 73856093u) ^ (static_cast<std::uint32_t>(y) * 19349663u) ^ (static_cast<std::uint32_t>(z) * 83492791u);
			h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
			return h & m_mask;
		}

		// kept between steps so that building the grid doesn't allocate
		std::vector<State> m_state;
		std::vector<glm::vec3> m_boxMin, m_boxMax;
		std::vector<glm::ivec3> m_low, m_high;
		std::vector<std::uint32_t> m_large, m_entryObject, m_seen;
		std::vector<int> m_head, m_next;
		std::vector<float> m_sizes;
		std::uint32_t m_mask = 0;
		bool m_hasMovers = false;
	};
}

namespace sh
{
	// buffers kept between steps so a step doesn't allocate
	struct PhysicsWorld::Scratch
	{
		std::vector<Collider> colliders;
		std::vector<Contact> contacts;
		std::vector<Event> events;
		std::vector<ActivePair> active;
		std::vector<ActivePair> touching;
		Broadphase broadphase;
	};

	PhysicsWorld::PhysicsWorld() : m_scratch(std::make_unique<Scratch>()) {}
	PhysicsWorld::~PhysicsWorld() = default;

	void PhysicsWorld::add(GameObject& object) { if (std::find(m_objects.begin(), m_objects.end(), &object) == m_objects.end()) m_objects.push_back(&object); }

	void PhysicsWorld::remove(GameObject& object)
	{
		m_pendingRemoval.push_back(&object);
		if (!m_stepping) flushRemovals(); // during a step it waits until the step is done
	}

	void PhysicsWorld::flushRemovals()
	{
		if (m_pendingRemoval.empty()) return;

		// sort the doomed once and then each list is cleaned in a single pass
		std::vector<GameObject*>& doomed = m_pendingRemoval;
		std::sort(doomed.begin(), doomed.end(), std::less<GameObject*>());
		doomed.erase(std::unique(doomed.begin(), doomed.end()), doomed.end());
		const auto isDoomed = [&doomed](GameObject* o) { return std::binary_search(doomed.begin(), doomed.end(), o, std::less<GameObject*>()); };

		m_objects.erase(std::remove_if(m_objects.begin(), m_objects.end(), isDoomed), m_objects.end());
		// forget their contacts so nothing is mistaken for them if the memory gets reused
		std::vector<ActivePair>& active = m_scratch->active;
		active.erase(std::remove_if(active.begin(), active.end(), [&](const ActivePair& p) { return isDoomed(p.key.first) || isDoomed(p.key.second); }), active.end());
		m_owned.erase(std::remove_if(m_owned.begin(), m_owned.end(), [&](const std::unique_ptr<GameObject>& o) { return isDoomed(o.get()); }), m_owned.end());
		m_pendingRemoval.clear();
	}

	void PhysicsWorld::clear()
	{
		if (m_stepping)
		{
			// callbacks are still being handed these objects so they go once the step is done
			m_pendingRemoval.insert(m_pendingRemoval.end(), m_objects.begin(), m_objects.end());
			return;
		}

		m_objects.clear();
		m_owned.clear();
		m_pendingRemoval.clear();
		m_scratch->active.clear();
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

		// leave drawing what it needs
		const float blend = interpolate ? std::clamp(m_accumulator / fixedTimeStep, 0.f, 1.f) : 1.f;
		for (GameObject* o : m_objects)
		{
			Physics& p = o->physics;
			if (o->transform.position != p.simulatedPosition) p.previousPosition = o->transform.position;	// the game moved it, so don't smooth from the old spot
			p.simulatedPosition = o->transform.position;
			p.renderBlend = blend;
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
		Scratch& s = *m_scratch;

		// 1. move everything that can move
		for (GameObject* o : m_objects)
		{
			Physics& p = o->physics;
			p.previousPosition = o->transform.position;
			p.grounded = false;	// worked out again below from this step's contacts
			if (!p.enabled || isImmovable(*o)) continue;

			if (p.useGravity) p.velocity += gravity * dt;
			if (p.drag > 0.f) p.velocity /= 1.f + p.drag * dt;
			o->transform.position += p.velocity * dt;
		}

		// 2. find every touching pair: the grid suggests the pairs that could touch, then a cheap box test, then the exact test for the two shapes
		s.colliders.clear();
		for (const GameObject* o : m_objects) s.colliders.push_back(o->collider());

		std::vector<Contact>& contacts = s.contacts;
		contacts.clear();

		s.broadphase.build(m_objects, s.colliders, broadphaseCellSize);
		s.broadphase.forEachCandidate([&](std::uint32_t i, std::uint32_t j)	// always i < j
			{
				GameObject& a = *m_objects[i];
				GameObject& b = *m_objects[j];
				if (!(a.physics.layer & b.physics.mask) || !(b.physics.layer & a.physics.mask)) return;
				if (!aabbOverlap(s.colliders[i], s.colliders[j])) return;

				Overlap overlap;
				if (!detect(a, s.colliders[i], b, s.colliders[j], overlap)) return;

				Contact c;
				c.a = &a;
				c.b = &b;
				c.normal = overlap.normal;
				c.depth = overlap.depth;
				c.relativeVelocity = velocityOf(a) - velocityOf(b);	// recorded before the response changes it
				c.trigger = a.physics.isTrigger || b.physics.isTrigger;
				c.order = (static_cast<std::uint64_t>(i) << 32) | j;
				contacts.push_back(c);
			});

		// the grid finds pairs in its own order, but the solver should always see them in object order
		std::sort(contacts.begin(), contacts.end(), [](const Contact& x, const Contact& y) { return x.order < y.order; });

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

		// 5. work out state by comparing with last step's touching pairs (both lists are sorted by key)
		std::vector<Event>& events = s.events;
		events.clear();
		s.touching.clear();

		for (const Contact& c : contacts)
		{
			const Pair key = pairKey(c.a, c.b);
			s.touching.push_back({ key, c.trigger });

			const Phase phase = hasPair(s.active, key) ? Phase::Stay : Phase::Enter;
			const float impact = std::abs(glm::dot(c.relativeVelocity, c.normal));

			// each object is told about the other, with the normal pointing the way *it* gets pushed
			events.push_back({ c.a, Collision{ c.b, c.normal, c.depth, c.relativeVelocity, impact }, phase, c.trigger });
			events.push_back({ c.b, Collision{ c.a, -c.normal, c.depth, -c.relativeVelocity, impact }, phase, c.trigger });
		}
		std::sort(s.touching.begin(), s.touching.end(), [](const ActivePair& x, const ActivePair& y) { return x.key < y.key; });

		for (const ActivePair& old : s.active)
		{
			if (hasPair(s.touching, old.key)) continue;
			events.push_back({ old.key.first,  Collision{ old.key.second, glm::vec3(0.f), 0.f, glm::vec3(0.f), 0.f }, Phase::Exit, old.trigger });
			events.push_back({ old.key.second, Collision{ old.key.first,  glm::vec3(0.f), 0.f, glm::vec3(0.f), 0.f }, Phase::Exit, old.trigger });
		}
		s.active.swap(s.touching);

		// remember where the simulation left everything
		for (GameObject* o : m_objects) o->physics.simulatedPosition = o->transform.position;

		// everything above is finished, so callbacks are free to change the world (removal waits for step 6)
		for (const Event& e : events) fire(e);

		// 6. apply the removals that callbacks asked for
		flushRemovals();
	}
}