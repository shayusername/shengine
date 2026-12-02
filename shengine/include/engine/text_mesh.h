#pragma once
#include <string>
#include <utility>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace sh
{
	class Font;

	class TextMesh
	{
	public:
		TextMesh();
		~TextMesh();

		TextMesh(const TextMesh&) = delete;
		TextMesh& operator=(const TextMesh&) = delete;
		TextMesh(TextMesh&& other) noexcept;
		TextMesh& operator=(TextMesh&& other) noexcept;

		// rebuilds the quads only if the font or string differs from last time, so it's cheap to call every frame
		void update(const Font& font, const std::string& string);
		void draw() const;

		bool empty() const { return m_vertexCount == 0; }

		// bounding box of the text in text space (pixels, y up)
		glm::vec2 boundsMin() const { return m_boundsMin; }
		glm::vec2 boundsMax() const { return m_boundsMax; }

	private:
		void release();

		unsigned int m_vao = 0;
		unsigned int m_vbo = 0;
		int m_vertexCount = 0;

		const Font* m_font = nullptr;
		std::string m_string;
		glm::vec2 m_boundsMin{ 0.f };
		glm::vec2 m_boundsMax{ 0.f };
	};
}