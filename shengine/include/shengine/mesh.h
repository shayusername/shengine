#pragma once
#include <type_traits>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>

#include "material.h"

namespace sh
{
	struct Vertex
	{
		glm::vec3 position;
		glm::vec3 normal;
		glm::vec2 uv;
	};

	// the GPU reads vertex arrays as raw bytes, so the layout must be exactly 8 tightly packed floats
	static_assert(std::is_trivially_copyable_v<Vertex>, "Vertex is uploaded to the GPU byte-for-byte");
	static_assert(sizeof(Vertex) == 8 * sizeof(float), "Vertex must have no padding");

	// owns a VAO/VBO/EBO
	class Mesh
	{
	public:
		Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, Material material = {});
		~Mesh();

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;
		Mesh(Mesh&& other) noexcept;
		Mesh& operator=(Mesh&& other) noexcept;

		void draw() const;

		// middle of the box around the vertices, used to sort transparent meshes
		const glm::vec3& centre() const { return m_centre; }

		const std::vector<Vertex>& vertices() const { return m_vertices; }
		const std::vector<unsigned int>& indices() const { return m_indices; }

		// buffer ids so a batch can build its own vao around the mesh data
		unsigned int vbo() const { return m_vbo; }
		unsigned int ebo() const { return m_ebo; }

		Material m_material;

	private:
		void setup();
		void release();

		std::vector<Vertex> m_vertices;
		std::vector<unsigned int> m_indices;
		unsigned int m_vao = 0;
		unsigned int m_vbo = 0;
		unsigned int m_ebo = 0;
		glm::vec3 m_centre{ 0.f };
	};
}