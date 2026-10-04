#include "../include/engine/text_mesh.h"
#include "../include/engine/font.h"

namespace sh
{
	TextMesh::TextMesh()
	{
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);

		glBindVertexArray(m_vao);
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		// one vec4 per vertex: <vec2 position, vec2 texture coordinate>
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(glm::vec4), nullptr);
		glBindVertexArray(0);
	}

	TextMesh::~TextMesh() { release(); }

	TextMesh::TextMesh(TextMesh&& o) noexcept
		: m_vao(std::exchange(o.m_vao, 0)), m_vbo(std::exchange(o.m_vbo, 0))
		, m_vertexCount(std::exchange(o.m_vertexCount, 0)), m_font(o.m_font)
		, m_string(std::move(o.m_string)), m_boundsMin(o.m_boundsMin), m_boundsMax(o.m_boundsMax)
	{
	}

	TextMesh& TextMesh::operator=(TextMesh&& o) noexcept
	{
		if (this != &o)
		{
			release();
			m_vao = std::exchange(o.m_vao, 0);
			m_vbo = std::exchange(o.m_vbo, 0);
			m_vertexCount = std::exchange(o.m_vertexCount, 0);
			m_font = o.m_font;
			m_string = std::move(o.m_string);
			m_boundsMin = o.m_boundsMin;
			m_boundsMax = o.m_boundsMax;
		}
		return *this;
	}

	void TextMesh::release()
	{
		glDeleteVertexArrays(1, &m_vao);
		glDeleteBuffers(1, &m_vbo);
		m_vao = m_vbo = 0;
	}

	void TextMesh::update(const Font& font, const std::string& string)
	{
		if (m_font == &font && m_string == string) return; // nothing changed
		m_font = &font;
		m_string = string;

		std::vector<glm::vec4> vertices;
		vertices.reserve(string.size() * 6);

		glm::vec2 pen(0.f); // where the next glyph's origin goes, on the baseline
		float widest = 0.f;

		for (char c : string)
		{
			if (c == '\r') continue;
			if (c == '\n')
			{
				widest = std::max(widest, pen.x);
				pen.x = 0.f;
				pen.y -= font.lineHeight();
				continue;
			}

			const Glyph& g = font.glyph(c);

			if (g.size.x > 0 && g.size.y > 0) // spaces have no bitmap
			{
				const float x = pen.x + g.bearing.x;
				const float y = pen.y - (g.size.y - g.bearing.y); // letters like 'g' hang below the baseline
				const float w = static_cast<float>(g.size.x);
				const float h = static_cast<float>(g.size.y);

				// two triangles; the top of the glyph bitmap is the first row of the atlas region
				vertices.push_back({ x, y + h, g.uvMin.x, g.uvMin.y });
				vertices.push_back({ x, y, g.uvMin.x, g.uvMax.y });
				vertices.push_back({ x + w, y, g.uvMax.x, g.uvMax.y });

				vertices.push_back({ x, y + h, g.uvMin.x, g.uvMin.y });
				vertices.push_back({ x + w, y, g.uvMax.x, g.uvMax.y });
				vertices.push_back({ x + w, y + h, g.uvMax.x, g.uvMin.y });
			}

			pen.x += g.advance;
		}
		widest = std::max(widest, pen.x);

		m_boundsMin = glm::vec2(0.f, pen.y - font.descent());
		m_boundsMax = glm::vec2(widest, font.ascent());

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec4), vertices.data(), GL_DYNAMIC_DRAW);
		m_vertexCount = static_cast<int>(vertices.size());
	}

	void TextMesh::draw() const
	{
		glBindVertexArray(m_vao);
		glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
		glBindVertexArray(0);
	}
}