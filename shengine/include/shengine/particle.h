#pragma once
#include <algorithm>
#include <random>
#include <vector>
#include <glm/glm.hpp>

#include "instance_batch.h"
#include "primitives.h"

namespace sh
{
	class Renderer;

	class Particle
	{
	public:
		// one particle
		struct Item
		{
			glm::vec3 position{ 0.f };
			glm::vec3 velocity{ 0.f };
			glm::vec3 colour{ 1.f };
			float age = 0.f;
		};

		Particle();

		// extra settings
		float lifetime = 1.5f;
		float spread = 0.25f;
		glm::vec3 gravity{ 0.f };
		bool billboard = false ;
		glm::vec3 areaScale{ 1.f };

		// transparency
		BlendMode blend = BlendMode::Opaque;
		float opacity = 1.f;
		bool fade = false; // fade out over each particle's life, needs Alpha or Additive
		std::shared_ptr<Texture> texture; // shape of each particle, a plain square without one

		// create particles from a range of colours
		void init(const glm::vec3& position, const glm::vec3& direction, float radius, float particleSize, const glm::vec3& colourStart, const glm::vec3& colourEnd, int density);
		// create particles with one colour
		void init(const glm::vec3& position, const glm::vec3& direction, float radius, float particleSize, const glm::vec3& colour, int density);

		void update(float deltaTime);
		void draw(Renderer& renderer) const;

		int count() const { return static_cast<int>(m_items.size()); }
		const std::vector<Item>& items() const { return m_items; }

	private:
		void spawn(std::size_t index, float age);
		void fillBatch(const glm::mat4& view) const;
		float random(float low, float high);
		glm::vec3 randomInSphere(float radius);

		std::vector<Item> m_items;
		float m_size = 0.f;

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