#include "shengine/mesh.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace
{
	// catch any index errors
	void validate(const std::vector<sh::Vertex>& vertices, const std::vector<unsigned int>& indices)
	{
		if (indices.size() % 3 != 0)
			throw std::invalid_argument("Mesh: index count must be a multiple of 3 (triangles only)");

		for (unsigned int index : indices)
			if (index >= vertices.size())
				throw std::out_of_range("Mesh: an index points past the end of the vertex list");
	}
}

namespace sh
{
	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, Material mat) : m_material(std::move(mat)), m_vertices(std::move(vertices)), m_indices(std::move(indices))
	{
		validate(m_vertices, m_indices); // before any GL objects exist, so a throw leaks nothing

		if (!m_vertices.empty())
		{
			glm::vec3 low = m_vertices.front().position, high = low;
			for (const Vertex& v : m_vertices)
			{
				low = glm::min(low, v.position);
				high = glm::max(high, v.position);
			}
			m_centre = (low + high) * 0.5f;
		}
		setup();
	}

	void Mesh::setup()
	{
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glGenBuffers(1, &m_ebo);

		glBindVertexArray(m_vao);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(Vertex), m_vertices.data(), GL_STATIC_DRAW);

		// the EBO binding is stored in the VAO, so it must be bound while the VAO is bound
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indices.size() * sizeof(unsigned int), m_indices.data(), GL_STATIC_DRAW);

		// attribute layout: 0 = position, 1 = normal, 2 = uv
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
		glEnableVertexAttribArray(2);

		glBindVertexArray(0);
	}

	Mesh::~Mesh() { release(); }

	Mesh::Mesh(Mesh&& other) noexcept : m_material(std::move(other.m_material)), m_vertices(std::move(other.m_vertices)), m_indices(std::move(other.m_indices)),
		m_vao(std::exchange(other.m_vao, 0)), m_vbo(std::exchange(other.m_vbo, 0)), m_ebo(std::exchange(other.m_ebo, 0)), m_centre(other.m_centre) {}

	Mesh& Mesh::operator=(Mesh&& other) noexcept
	{
		if (this != &other)
		{
			release();
			m_material = std::move(other.m_material);
			m_vertices = std::move(other.m_vertices);
			m_indices = std::move(other.m_indices);
			m_vao = std::exchange(other.m_vao, 0);
			m_vbo = std::exchange(other.m_vbo, 0);
			m_ebo = std::exchange(other.m_ebo, 0);
			m_centre = other.m_centre;
		}
		return *this;
	}

	void Mesh::release()
	{
		glDeleteVertexArrays(1, &m_vao);
		glDeleteBuffers(1, &m_vbo);
		glDeleteBuffers(1, &m_ebo);
		m_vao = m_vbo = m_ebo = 0;
	}

	void Mesh::draw() const
	{
		glBindVertexArray(m_vao);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_indices.size()), GL_UNSIGNED_INT, nullptr);
		glBindVertexArray(0); // stops later code from accidentally changing this mesh's buffer bindings
	}
}