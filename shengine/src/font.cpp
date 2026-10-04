#include "../include/engine/font.h"

#include <ft2build.h>
#include FT_FREETYPE_H

namespace
{
	constexpr unsigned char kFirstChar = 32; // space
	constexpr unsigned char kLastChar = 126; // ~
	constexpr int kAtlasWidth = 1024;
	constexpr int kPadding = 1; // empty pixels around each glyph, so linear filtering can't pull in a neighbour

	// RAII wrappers so FreeType is cleaned up even if we throw halfway through
	struct FreeTypeLibrary { FT_Library handle = nullptr; ~FreeTypeLibrary() { if (handle) FT_Done_FreeType(handle); } };
	struct FreeTypeFace { FT_Face handle = nullptr;    ~FreeTypeFace() { if (handle) FT_Done_Face(handle); } };

	// a rendered glyph waiting to be packed into the atlas
	struct Rendered
	{
		sh::Glyph glyph;
		std::vector<unsigned char> pixels; // size.x * size.y, tightly packed
		glm::ivec2 atlasPos{ 0 };
	};
}

namespace sh
{
	Font::Font(const std::string& path, unsigned int pixelSize) : m_path(path), m_pixelSize(pixelSize)
	{
		if (pixelSize == 0) throw std::invalid_argument("Font: pixel size must be greater than 0");

		FreeTypeLibrary ft;
		if (FT_Init_FreeType(&ft.handle)) throw std::runtime_error("failed to initialise FreeType");

		FreeTypeFace face; // declared after the library, so it's destroyed first
		if (FT_New_Face(ft.handle, path.c_str(), 0, &face.handle)) throw std::runtime_error("failed to load font '" + path + "'");

		FT_Set_Pixel_Sizes(face.handle, 0, pixelSize); // width 0 = work it out from the height

		// line metrics come in 26.6 fixed point (1/64 of a pixel)
		const FT_Size_Metrics& metrics = face.handle->size->metrics;
		m_ascent = metrics.ascender / 64.f;
		m_descent = -metrics.descender / 64.f;
		m_lineHeight = metrics.height / 64.f;

		// ---- 1. render every glyph ----
		std::vector<Rendered> rendered(kGlyphCount);
		for (unsigned char c = kFirstChar; c <= kLastChar; ++c)
		{
			Rendered& r = rendered[c - kFirstChar];
			if (FT_Load_Char(face.handle, c, FT_LOAD_RENDER)) continue; // leave this one empty

			const FT_GlyphSlot slot = face.handle->glyph;
			const FT_Bitmap& bitmap = slot->bitmap;

			r.glyph.size = glm::ivec2(static_cast<int>(bitmap.width), static_cast<int>(bitmap.rows));
			r.glyph.bearing = glm::ivec2(slot->bitmap_left, slot->bitmap_top);
			r.glyph.advance = static_cast<float>(slot->advance.x >> 6); // whole pixels keep text sharp

			// copy row by row
			r.pixels.resize(static_cast<size_t>(bitmap.width) * bitmap.rows);
			for (unsigned int row = 0; row < bitmap.rows; ++row)
				std::memcpy(&r.pixels[static_cast<size_t>(row) * bitmap.width], bitmap.buffer + static_cast<ptrdiff_t>(row) * bitmap.pitch, bitmap.width);
		}

		// ---- 2. pack them into rows (left to right, then down) ----
		int x = kPadding, y = kPadding, rowHeight = 0;
		for (Rendered& r : rendered)
		{
			const int w = r.glyph.size.x, h = r.glyph.size.y;
			if (w == 0 || h == 0) continue; // spaces have no bitmap

			if (w + 2 * kPadding > kAtlasWidth)
				throw std::runtime_error("font size is too large for the glyph atlas");

			if (x + w + kPadding > kAtlasWidth) // row is full so start the next one
			{
				x = kPadding;
				y += rowHeight + kPadding;
				rowHeight = 0;
			}

			r.atlasPos = glm::ivec2(x, y);
			x += w + kPadding;
			rowHeight = std::max(rowHeight, h);
		}
		const int atlasHeight = y + rowHeight + kPadding;

		// ---- 3. build the atlas image and record each glyph's UV rectangle ----
		std::vector<unsigned char> atlas(static_cast<size_t>(kAtlasWidth) * atlasHeight, 0);

		for (int i = 0; i < kGlyphCount; ++i)
		{
			Rendered& r = rendered[i];
			const int w = r.glyph.size.x, h = r.glyph.size.y;

			if (w > 0 && h > 0)
			{
				for (int row = 0; row < h; ++row)
					std::memcpy(&atlas[static_cast<size_t>(r.atlasPos.y + row) * kAtlasWidth + r.atlasPos.x],
						&r.pixels[static_cast<size_t>(row) * w], w);

				r.glyph.uvMin = glm::vec2(r.atlasPos.x / static_cast<float>(kAtlasWidth),
					r.atlasPos.y / static_cast<float>(atlasHeight));
				r.glyph.uvMax = glm::vec2((r.atlasPos.x + w) / static_cast<float>(kAtlasWidth),
					(r.atlasPos.y + h) / static_cast<float>(atlasHeight));
			}
			m_glyphs[i] = r.glyph;
		}

		m_atlas = std::make_unique<Texture>(Texture::fromGrey(atlas.data(), kAtlasWidth, atlasHeight));
	}

	const Glyph& Font::glyph(char c) const
	{
		const unsigned char u = static_cast<unsigned char>(c);
		if (u < kFirstChar || u > kLastChar) return m_glyphs['?' - kFirstChar];
		return m_glyphs[u - kFirstChar];
	}
}