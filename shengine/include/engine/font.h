#pragma once
#include <array>
#include <memory>
#include <string>
#include <glm/glm.hpp>
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "texture.h"

namespace sh
{
	// where one character lives in the atlas, and how to place it
	struct Glyph
	{
		glm::ivec2 size{ 0 }; // bitmap size
		glm::ivec2 bearing{ 0 }; // from the pen (on the baseline) to the bitmap's left edge / top edge
		float advance = 0.f; // how far the pen moves after this glyph
		glm::vec2 uvMin{ 0.f }; // region of the atlas
		glm::vec2 uvMax{ 0.f };
	};

	class Font
	{
	public:
		Font(const std::string& path, unsigned int pixelSize);

		Font(const Font&) = delete;
		Font& operator=(const Font&) = delete;

		const Glyph& glyph(char c) const; // printable ASCII, anything else gives '?'
		const Texture& atlas() const { return *m_atlas; }

		float ascent() const { return m_ascent; } // baseline up to the top of the line
		float descent() const { return m_descent; } // baseline down to the bottom of the line (positive)
		float lineHeight() const { return m_lineHeight; } // baseline to baseline
		unsigned int pixelSize() const { return m_pixelSize; }
		const std::string& path() const { return m_path; }

	private:
		static constexpr int kGlyphCount = 95; // ASCII 32 to 126

		std::string m_path;
		unsigned int m_pixelSize;
		float m_ascent = 0.f;
		float m_descent = 0.f;
		float m_lineHeight = 0.f;
		std::array<Glyph, kGlyphCount> m_glyphs;
		std::unique_ptr<Texture> m_atlas;
	};
}