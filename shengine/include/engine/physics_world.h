#pragma once
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>

#include "game_object.h"

namespace sh
{
	class PhysicsWorld
	{
	public:
		glm::vec3 gravity{ 0.f, -9.81f, 0.f }; // metres per second squared
		float fixedTimeStep = 1.f / 120.f; // the simulation always advances in steps this size
		int maxStepsPerFrame = 10; // a very slow frame makes the game slow down instead of spiralling
		int solverIterations = 4; // more = steadier stacks, a little slower
		bool interpolate = true; // draw objects between their last two physics steps
		float broadphaseCellSize = 0.f; // 0 = chosen from the size of your objects
		
		PhysicsWorld();
		~PhysicsWorld();

		PhysicsWorld(const PhysicsWorld&) = delete;
		PhysicsWorld& operator=(const PhysicsWorld&) = delete;

		// registers an object you own
		void add(GameObject& object);

		// builds an object that the world owns and returns a reference that stays valid until it's removed
		template <typename T, typename... Args>
		T& create(Args&&... args)
		{
			static_assert(std::is_base_of_v<GameObject, T>, "create<T>: T must derive from GameObject");
			std::unique_ptr<T> owned = std::make_unique<T>(std::forward<Args>(args)...);
			T& reference = *owned;
			m_objects.push_back(&reference);
			m_owned.push_back(std::move(owned));
			return reference;
		}

		void remove(GameObject& object); // takes the object out of the world, and deletes it if the world owns it
		void clear(); // removes everything
		void step(float frameDt); // advances the simulation by one frame's worth of time

		const std::vector<GameObject*>& objects() const { return m_objects; }

	private:
		void applyForces(float dt);
		void simulate(float dt);
		void flushRemovals();

		std::vector<GameObject*> m_objects;
		std::vector<std::unique_ptr<GameObject>> m_owned;
		std::vector<GameObject*> m_pendingRemoval;
		struct Scratch;
		std::unique_ptr<Scratch> m_scratch;
		float m_accumulator = 0.f;
		bool m_stepping = false;
	};
}