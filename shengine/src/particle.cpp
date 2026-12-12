#include "../include/engine/particle.h"
#include "../include/engine/renderer.h"

namespace
{
	constexpr float kMaxStep = 0.1f;
	constexpr float kMinLifetime = 0.01f;
}

namespace sh
{
	Particle::Particle() : m_rng(std::random_device{}()) {}

	void Particle::init(const glm::vec3& position, const glm::vec3& direction, float radius, float particleSize, const glm::vec3& colourStart, const glm::vec3& colourEnd, int density)
	{
		m_position = position;
		m_direction = direction;
		m_radius = std::max(radius, 0.f);
		m_colourStart = colourStart;
		m_colourEnd = colourEnd;

		const std::size_t count = static_cast<std::size_t>(std::max(density, 0));
		const float size = std::max(particleSize, 0.f);
		const float life = std::max(lifetime, kMinLifetime);

		// all particles share one mesh and one material
		m_batch.setMesh(primitives::quad());
		m_batch.m_material.specular = glm::vec3(0.f);
		m_batch.reserve(count);

		m_quads.clear();
		m_motion.clear();
		m_quads.reserve(count);
		m_motion.resize(count);

		for (std::size_t i = 0; i < count; ++i)
		{
			// create single particle
			Quad& quad = m_quads.emplace_back();
			quad.transform.scale = glm::vec3(size, size, 1.f);
			quad.material.specular = glm::vec3(0.f);

			// start particle part-way through its life so the collection is full on first frame
			spawn(i, random(0.f, life));
		}
	}

	void Particle::init(const glm::vec3& position, const glm::vec3& direction, float radius, float particleSize, const glm::vec3& colour, int density)
	{
		init(position, direction, radius, particleSize, colour, colour, density);
	}

	void Particle::update(float deltaTime)
	{
		const float dt = std::clamp(deltaTime, 0.f, kMaxStep);
		const float life = std::max(lifetime, kMinLifetime);

		// update the position by delta time
		for (std::size_t i = 0; i < m_quads.size(); ++i)
		{
			Motion& motion = m_motion[i];
			motion.age += dt;

			if (motion.age >= life)
			{
				spawn(i, 0.f);
				continue;
			}

			motion.velocity += gravity * dt;
			m_quads[i].transform.position += motion.velocity * dt;
		}
	}

	void Particle::draw(Renderer& renderer) const
	{
		if (billboard)
		{
			// quads face +Z so aim that at camera and camera's back is the 3rd row of matrix
			const glm::mat4& view = renderer.view();
			const glm::vec3 back(view[0][2], view[1][2], view[2][2]);
			const glm::vec3 rotation(glm::degrees(-std::asin(std::clamp(back.y, -1.f, 1.f))), glm::degrees(std::atan2(back.x, back.z)), 0.f);

			for (Quad& quad : m_quads) quad.transform.rotation = rotation;
		}

		// copy this frame's position and colours into the batch to draw all particles at once
		m_batch.clear();
		for (const Quad& quad : m_quads) m_batch.add(quad.transform, quad.material.ambient, quad.material.diffuse);
		renderer.draw(m_batch);
	}

	void Particle::spawn(std::size_t index, float age)
	{
		glm::vec3 position = m_position + randomInSphere(m_radius) * areaScale;
		glm::vec3 velocity = m_direction + randomInSphere(std::max(spread, 0.f) * glm::length(m_direction));

		// move to correct pos if starting part way through life
		position += velocity * age + 0.5f * gravity * age * age;
		velocity += gravity * age;

		m_quads[index].transform.position = position;
		m_motion[index].velocity = velocity;
		m_motion[index].age = age;

		// pick random colour between two colours or same colour produces one result
		const glm::vec3 colour = m_colourStart + (m_colourEnd - m_colourStart) * random(0.f, 1.f);
		m_quads[index].material.ambient = colour;
		m_quads[index].material.diffuse = colour;
	}

	float Particle::random(float low, float high)
	{
		return std::uniform_real_distribution<float>(low, high)(m_rng);
	}

	glm::vec3 Particle::randomInSphere(float radius)
	{
		if (radius <= 0.f) return glm::vec3(0.f);

		// pick a point in surrounding cube and retry until it lands inside the sphere
		glm::vec3 p;
		do { p = glm::vec3(random(-1.f, 1.f), random(-1.f, 1.f), random(-1.f, 1.f)); } while (glm::dot(p, p) > 1.f);
		return p * radius;
	}
}