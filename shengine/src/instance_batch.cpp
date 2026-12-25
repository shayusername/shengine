#include "shengine/instance_batch.h"

#include <algorithm>

namespace
{
	// attribute locations used by vertex shader
	constexpr GLuint kModelLocation = 3;
	constexpr GLuint kAmbientLocation = 7;
	constexpr GLuint kDiffuseLocation = 8;
	constexpr GLuint kOpacityLocation = 9;
}

namespace sh
{
	InstanceBatch::InstanceBatch(std::shared_ptr<const Mesh> mesh, Material material) : m_material(std::move(material)), m_mesh(std::move(mesh)) {}

	InstanceBatch::~InstanceBatch() { release(); }

	InstanceBatch::InstanceBatch(const InstanceBatch& other) : m_material(other.m_material), m_mesh(other.m_mesh),  m_instances(other.m_instances) {}

	InstanceBatch& InstanceBatch::operator=(const InstanceBatch& other)
	{
		if (this != &other)
		{
			// the buffers belong to old data so are rebuilt on next draw
			release();
			m_material = other.m_material;
			m_mesh = other.m_mesh;
			m_instances = other.m_instances;
			m_dirty = true;
		}
		return *this;
	}

	InstanceBatch::InstanceBatch(InstanceBatch&& other) noexcept : m_material(std::move(other.m_material)), m_mesh(std::move(other.m_mesh)), m_instances(std::move(other.m_instances)), 
		m_vao(std::exchange(other.m_vao, 0)), m_instanceVbo(std::exchange(other.m_instanceVbo, 0)), m_dirty(other.m_dirty) {}

	InstanceBatch& InstanceBatch::operator=(InstanceBatch&& other) noexcept
	{
		if (this != &other)
		{
			release();
			m_material = std::move(other.m_material);
			m_mesh = std::move(other.m_mesh);
			m_instances = std::move(other.m_instances);
			m_vao = std::exchange(other.m_vao, 0);
			m_instanceVbo = std::exchange(other.m_instanceVbo, 0);
			m_dirty = other.m_dirty;
		}
		return *this;
	}

	void InstanceBatch::setMesh(std::shared_ptr<const Mesh> mesh)
	{
		if (m_mesh == mesh) return;

		// the vao is built around the buffers so must be remade
		release();
		m_mesh = std::move(mesh);
		m_dirty = true;
	}

	void InstanceBatch::clear()
	{
		// the capacity is kept so refilling every frame does not realloate
		m_instances.clear();
		m_dirty = true;
	}

	std::size_t InstanceBatch::add(const Transform& transform, const glm::vec3& ambient, const glm::vec3& diffuse)
	{
		m_instances.push_back(Instance{ transform.matrix(), ambient, diffuse });
		m_dirty = true;
		return m_instances.size() - 1;
	}

	void InstanceBatch::set(std::size_t index, const Transform& transform, const glm::vec3& ambient, const glm::vec3 diffuse)
	{
		if (index >= m_instances.size()) return;

		// the opacity is kept
		Instance& instance = m_instances[index];
		instance.model = transform.matrix();
		instance.ambient = ambient;
		instance.diffuse = diffuse;
		m_dirty = true;
	}

	void InstanceBatch::setTransform(std::size_t index, const Transform& transform)
	{
		if (index >= m_instances.size()) return; 

		m_instances[index].model = transform.matrix();
		m_dirty = true;
	}

	void InstanceBatch::setColour(std::size_t index, const glm::vec3& ambient, const glm::vec3& diffuse)
	{
		if (index >= m_instances.size()) return;

		m_instances[index].ambient = ambient;
		m_instances[index].diffuse = diffuse;
		m_dirty = true;
	}

	void InstanceBatch::setOpacity(std::size_t index, float opacity)
	{
		if (index >= m_instances.size()) return;

		m_instances[index].opacity = opacity;
		m_dirty = true;
	}

	void InstanceBatch::sortBackToFront(const glm::mat4& view)
	{
		// the camera looks down its negative z axis, so the smallest z is the farthest
		auto viewZ = [&view](const Instance& i) { return (view * i.model[3]).z; };
		std::sort(m_instances.begin(), m_instances.end(), [&](const Instance& a, const Instance& b) { return viewZ(a) < viewZ(b); });
		m_dirty = true;
	}

	glm::vec3 InstanceBatch::centre() const
	{
		glm::vec3 sum(0.f);
		for (const Instance& instance : m_instances) sum += glm::vec3(instance.model[3]);
		return m_instances.empty() ? sum : sum / static_cast<float>(m_instances.size());
	}

	void InstanceBatch::createBuffers() const
	{
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_instanceVbo);

		glBindVertexArray(m_vao);

		// the vertices and indices owned by the mesh
		glBindBuffer(GL_ARRAY_BUFFER, m_mesh->vbo());
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_mesh->ebo());

		// per instance data a divisor of 1 moves to the next instance
		glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
		for (GLuint column = 0; column < 4; ++column)
		{
			const GLuint location = kModelLocation + column;
			glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(Instance), (void*)(offsetof(Instance, model) + column * sizeof(glm::vec4)));
			glEnableVertexAttribArray(location);
			glVertexAttribDivisor(location, 1);
		}

		glVertexAttribPointer(kAmbientLocation, 3, GL_FLOAT, GL_FALSE, sizeof(Instance), (void*)offsetof(Instance, ambient));
		glEnableVertexAttribArray(kAmbientLocation);
		glVertexAttribDivisor(kAmbientLocation, 1);

		glVertexAttribPointer(kDiffuseLocation, 3, GL_FLOAT, GL_FALSE, sizeof(Instance), (void*)offsetof(Instance, diffuse));
		glEnableVertexAttribArray(kDiffuseLocation);
		glVertexAttribDivisor(kDiffuseLocation, 1);

		glVertexAttribPointer(kOpacityLocation, 1, GL_FLOAT, GL_FALSE, sizeof(Instance), (void*)offsetof(Instance, opacity));
		glEnableVertexAttribArray(kOpacityLocation);
		glVertexAttribDivisor(kOpacityLocation, 1);

		glBindVertexArray(0);
	}

	void InstanceBatch::upload() const
	{
		if (!m_vao) createBuffers();
		if (!m_dirty) return;

		// only sends data when something changed
		glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
		glBufferData(GL_ARRAY_BUFFER, m_instances.size() * sizeof(Instance), m_instances.data(), GL_DYNAMIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		m_dirty = false;
	}

	void InstanceBatch::draw() const
	{
		if (!m_mesh || m_instances.empty()) return;

		upload();

		glBindVertexArray(m_vao);
		glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(m_mesh->indices().size()), GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(m_instances.size()));
		glBindVertexArray(0);
	}

	void InstanceBatch::release()
	{
		if (m_vao) glDeleteVertexArrays(1, &m_vao);
		if (m_instanceVbo) glDeleteBuffers(1, &m_instanceVbo);
		m_vao = m_instanceVbo = 0;
	}
}