#include "shengine/particle.h"
#include "shengine/renderer.h"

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
		m_size = std::max(particleSize, 0.f);
		const float life = std::max(lifetime, kMinLifetime);

		// all particles share one mesh and one material
		m_batch.setMesh(primitives::quad());
		m_batch.m_material.specular = glm::vec3(0.f);
		m_batch.m_material.cull = CullMode::None; // particles are flat

		m_items.assign(count, Item{});
		for (std::size_t i = 0; i < count; ++i)
		{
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
		for (std::size_t i = 0; i < m_items.size(); ++i)
		{
			Item& item = m_items[i];
			item.age += dt;

			if (item.age >= life)
			{
				spawn(i, 0.f);
				continue;
			}

			item.velocity += gravity * dt;
			item.position += item.velocity * dt;
		}
	}

	void Particle::draw(Renderer& renderer) const
	{
		m_batch.m_material.blend = blend;
		m_batch.m_material.opacity = opacity;
		m_batch.m_material.diffuseMap = texture;

		fillBatch(renderer.view());

		// adding light gives the same result in any order, mixing does not
		if (blend == BlendMode::Alpha) m_batch.sortBackToFront(renderer.view());
		renderer.draw(m_batch);
	}

	void Particle::spawn(std::size_t index, float age)
	{
		glm::vec3 position = m_position + randomInSphere(m_radius) * areaScale;
		glm::vec3 velocity = m_direction + randomInSphere(std::max(spread, 0.f) * glm::length(m_direction));

		// move to correct pos if starting part way through life
		position += velocity * age + 0.5f * gravity * age * age;
		velocity += gravity * age;

		Item& item = m_items[index];
		item.position = position;
		item.velocity = velocity;
		item.age = age;

		// pick random colour between two colours or same colour produces one result
		item.colour = m_colourStart + (m_colourEnd - m_colourStart) * random(0.f, 1.f);
	}

	void Particle::fillBatch(const glm::mat4& view) const
	{
		// every particle has the same size and faces same direction
		glm::vec3 axisX(m_size, 0.f, 0.f);
		glm::vec3 axisY(0.f, m_size, 0.f);
		glm::vec3 axisZ(0.f, 0.f, 1.f);

		if (billboard)
		{
			// the rows of the view matrix and the camera's directions
			axisX = glm::vec3(view[0][0], view[1][0], view[2][0]) * m_size;
			axisY = glm::vec3(view[0][1], view[1][1], view[2][1]) * m_size;
			axisZ = glm::vec3(view[0][2], view[1][2], view[2][2]);
		}

		const glm::vec4 columnX(axisX, 0.f);
		const glm::vec4 columnY(axisY, 0.f);
		const glm::vec4 columnZ(axisZ, 0.f);

		std::vector<InstanceBatch::Instance>& instances = m_batch.instances();
		instances.resize(m_items.size());
		for (std::size_t i = 0; i < m_items.size(); ++i)
		{
			const Item& item = m_items[i];
			InstanceBatch::Instance& instance = instances[i];
			instance.model[0] = columnX;
			instance.model[1] = columnY;
			instance.model[2] = columnZ;
			instance.model[3] = glm::vec4(item.position, 1.f);
			instance.ambient = item.colour;
			instance.diffuse = item.colour;
			instance.opacity = fade ? std::clamp(1.f - item.age / std::max(lifetime, kMinLifetime), 0.f, 1.f) : 1.f;
		}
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