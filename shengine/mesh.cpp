#include "mesh.h"

#include <cstddef>
#include <utility>

namespace sh
{
	Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) : m_indexCount(static_cast<int>(indices.size()))
	{
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glGenBuffers(1, &m_ebo);

		glBindVertexArray(m_vao);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		// the EBO binding is stored in the VAO, so it must be bound while the VAO is bound
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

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

	Mesh::Mesh(Mesh&& o) noexcept : m_vao(std::exchange(o.m_vao, 0)), m_vbo(std::exchange(o.m_vbo, 0)), m_ebo(std::exchange(o.m_ebo, 0)), m_indexCount(o.m_indexCount) {}

	Mesh& Mesh::operator=(Mesh&& o) noexcept
	{
		if (this != &o)
		{
			release();
			m_vao = std::exchange(o.m_vao, 0);
			m_vbo = std::exchange(o.m_vbo, 0);
			m_ebo = std::exchange(o.m_ebo, 0);
			m_indexCount = o.m_indexCount;
		}
		return *this;
	}

	void Mesh::release()
	{
		// deleting id 0 is silently ignored by OpenGL, so moved-from meshes are safe
		glDeleteVertexArrays(1, &m_vao);
		glDeleteBuffers(1, &m_vbo);
		glDeleteBuffers(1, &m_ebo);
		m_vao = m_vbo = m_ebo = 0;
	}

	void Mesh::draw() const
	{
		glBindVertexArray(m_vao);
		glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
	}

	Mesh Mesh::createCube()
	{
		struct Face { glm::vec3 normal, u, v; };
		static const Face faces[] = {
			{ { 0,  0,  1}, { 1, 0,  0}, {0, 1,  0} },	// +Z
			{ { 0,  0, -1}, {-1, 0,  0}, {0, 1,  0} },	// -Z
			{ { 1,  0,  0}, { 0, 0, -1}, {0, 1,  0} },	// +X
			{ {-1,  0,  0}, { 0, 0,  1}, {0, 1,  0} },	// -X
			{ { 0,  1,  0}, { 1, 0,  0}, {0, 0, -1} },	// +Y
			{ { 0, -1,  0}, { 1, 0,  0}, {0, 0,  1} },	// -Y
		};
		static const glm::vec2 corners[4] = { {-1, -1}, {1, -1}, {1, 1}, {-1, 1} };

		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (const Face& f : faces)
		{
			const unsigned int base = static_cast<unsigned int>(vertices.size());
			for (const glm::vec2& c : corners)
			{
				Vertex vert;
				vert.position = 0.5f * (f.normal + c.x * f.u + c.y * f.v);
				vert.normal = f.normal;
				vert.uv = 0.5f * (c + 1.f);
				vertices.push_back(vert);
			}
			indices.insert(indices.end(), { base, base + 1, base + 2, base + 2, base + 3, base });
		}

		return Mesh(vertices, indices);
	}
}