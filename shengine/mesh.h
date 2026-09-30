#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace sh
{
	struct Vertex
	{
		glm::vec3 position;
		glm::vec3 normal;
		glm::vec2 uv;
	};

	// owns a VAO/VBO/EBO
	class Mesh
	{
	public:
		Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
		~Mesh();

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;
		Mesh(Mesh&& other) noexcept;
		Mesh& operator=(Mesh&& other) noexcept;

		void draw() const;

		static Mesh createCube();	// unit cube centred on the origin

	private:
		void release();

		unsigned int m_vao = 0;
		unsigned int m_vbo = 0;
		unsigned int m_ebo = 0;
		int m_indexCount = 0;
	};
}