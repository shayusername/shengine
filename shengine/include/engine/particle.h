#pragma once
#include <random>
#include "quad.h"
#include "instance_batch.h"

namespace sh
{
	class Renderer;

	class Particle
	{
	public:
		Particle();

		// extra settings
		float lifetime = 1.5f;
		float spread = 0.25f;
		glm::vec3 gravity{ 0.f };
		bool billboard = false ;
		glm::vec3 areaScale{ 1.f };

		// create particles from a range of colours
		void init(const glm::vec3& position, const glm::vec3& direction, float radius, float particleSize, const glm::vec3& colourStart, const glm::vec3& colourEnd, int density);
		// create particles with one colour
		void init(const glm::vec3& position, const glm::vec3& direction, float radius, float particleSize, const glm::vec3& colour, int density);

		void update(float deltaTime);
		void draw(Renderer& renderer) const;

		int count() const { return static_cast<int>(m_quads.size()); }
		const std::vector<Quad>& quads() const { return m_quads; }


	private:
		struct Motion
		{
			glm::vec3 velocity{ 0.f };
			float age = 0.f;
		};

		void spawn(std::size_t index, float age);
		float random(float low, float high);
		glm::vec3 randomInSphere(float radius);

		// mutable means that draw() can turn them to face the camera
		mutable std::vector<Quad> m_quads;
		std::vector<Motion> m_motion;

		// every particle is draw in batch
		mutable InstanceBatch m_batch;
		std::mt19937 m_rng;

		glm::vec3 m_position{ 0.f };
		glm::vec3 m_direction{ 0.f };
		glm::vec3 m_colourStart{ 1.f };
		glm::vec3 m_colourEnd{ 1.f };
		float m_radius = 0.f;
	};
}