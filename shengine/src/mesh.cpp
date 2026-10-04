#include "../include/engine/mesh.h"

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
	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, Material mat) : material(std::move(mat)), m_vertices(std::move(vertices)), m_indices(std::move(indices))
	{
		validate(m_vertices, m_indices); // before any GL objects exist, so a throw leaks nothing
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

	Mesh::Mesh(Mesh&& o) noexcept : material(std::move(o.material)), m_vertices(std::move(o.m_vertices)), m_indices(std::move(o.m_indices)), 
		m_vao(std::exchange(o.m_vao, 0)), m_vbo(std::exchange(o.m_vbo, 0)), m_ebo(std::exchange(o.m_ebo, 0)) {}

	Mesh& Mesh::operator=(Mesh&& o) noexcept
	{
		if (this != &o)
		{
			release();
			material = std::move(o.material);
			m_vertices = std::move(o.m_vertices);
			m_indices = std::move(o.m_indices);
			m_vao = std::exchange(o.m_vao, 0);
			m_vbo = std::exchange(o.m_vbo, 0);
			m_ebo = std::exchange(o.m_ebo, 0);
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

		return Mesh(std::move(vertices), std::move(indices));
	}

	Mesh Mesh::createPlane(float size, float uvRepeat)
	{
		const float h = size * 0.5f;
		const glm::vec3 up(0.f, 1.f, 0.f);

		std::vector<Vertex> vertices = {
			{ {-h, 0.f, -h}, up, {0.f,       0.f      } },
			{ {-h, 0.f,  h}, up, {0.f,       uvRepeat } },
			{ { h, 0.f,  h}, up, {uvRepeat,  uvRepeat } },
			{ { h, 0.f, -h}, up, {uvRepeat,  0.f      } },
		};

		// counter-clockwise when seen from above, so the front face points up
		std::vector<unsigned int> indices = { 0, 1, 2, 0, 2, 3 };

		return Mesh(std::move(vertices), std::move(indices));
	}
}