#include "shengine/texture.h"

#include <memory>
#include <stdexcept>
#include <utility>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace
{
	// what each texture uint currently holds
	constexpr unsigned int kTrackedUints = 16;
	unsigned int g_boundTexture[kTrackedUints] = {};

	// deleting a texture empties any uint holding it and id can be used again
	void forgetTexture(unsigned int id)
	{
		for (unsigned int& bound : g_boundTexture)
			if (bound == id) bound = 0;
	}

	// binds a texture that is being created
	void bindForSetup(unsigned int id)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, id);
		g_boundTexture[0] = id;
	}
}

namespace sh
{
	Texture::Texture(const std::string& path, bool flipVertically, TextureWrap wrap)
	{
		stbi_set_flip_vertically_on_load(flipVertically);

		int width, height, channels;
		std::unique_ptr<unsigned char, decltype(&stbi_image_free)> data(
			stbi_load(path.c_str(), &width, &height, &channels, 0), stbi_image_free);

		if (!data)
			throw std::runtime_error("failed to load texture '" + path + "': " + stbi_failure_reason());

		upload(data.get(), width, height, channels, wrap);
	}

	Texture Texture::solid(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
	{
		Texture t;
		const unsigned char pixel[4] = { r, g, b, a };
		t.upload(pixel, 1, 1, 4);
		return t;
	}

	Texture Texture::fromPixels(const unsigned char* rgba, int width, int height, TextureWrap wrap)
	{
		Texture t;
		t.upload(rgba, width, height, 4, wrap);
		return t;
	}

	Texture Texture::fromGrey(const unsigned char* data, int width, int height)
	{
		Texture t;
		glGenTextures(1, &t.m_id);
		bindForSetup(t.m_id);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // one byte per pixel

		// a glyph's edge must never pull in pixels from the other side of the atlas
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // no mipmaps: glyphs are drawn near 1:1
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, data);
		return t;
	}

	Texture Texture::renderTarget(int width, int height)
	{
		Texture t;
		glGenTextures(1, &t.m_id);
		t.resizeTarget(width, height);

		// no mipmaps as they would have to be remade every frame
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		// effects sample past the edge which must not wrap round to the other side
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		return t;
	}

	void Texture::resizeTarget(int width, int height)
	{
		bindForSetup(m_id);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
	}

	void Texture::upload(const unsigned char* data, int width, int height, int channels, TextureWrap wrap)
	{
		GLenum format;
		switch (channels)
		{
		case 1: format = GL_RED;  break;
		case 2: format = GL_RG;   break;
		case 3: format = GL_RGB;  break;
		case 4: format = GL_RGBA; break;
		default: throw std::runtime_error("unsupported texture channel count: " + std::to_string(channels));
		}

		glGenTextures(1, &m_id);
		bindForSetup(m_id);

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		if (channels == 1)
		{
			const GLint swizzle[4] = { GL_RED, GL_RED, GL_RED, GL_ONE };
			glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
		}
		else if (channels == 2)
		{
			const GLint swizzle[4] = { GL_RED, GL_RED, GL_RED, GL_GREEN };
			glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
		}

		const GLint wrapMode = wrap == TextureWrap::Clamp ? GL_CLAMP_TO_EDGE : GL_REPEAT;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}

	Texture::~Texture() 
	{ 
		forgetTexture(m_id);
		glDeleteTextures(1, &m_id);
	}

	Texture::Texture(Texture&& o) noexcept : m_id(std::exchange(o.m_id, 0)) {}

	Texture& Texture::operator=(Texture&& o) noexcept
	{
		if (this != &o)
		{
			forgetTexture(m_id);
			glDeleteTextures(1, &m_id);
			m_id = std::exchange(o.m_id, 0);
		}
		return *this;
	}

	void Texture::bind(unsigned int unit) const
	{
		if (unit < kTrackedUints && g_boundTexture[unit] == m_id) return;

		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, m_id);
		if (unit < kTrackedUints) g_boundTexture[unit] = m_id;
	}
}