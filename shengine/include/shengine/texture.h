#pragma once
#include <string>
#include <glad/glad.h>

namespace sh
{
	// what happens to texture coordinates outside 0 to 1
	enum class TextureWrap
	{
		Repeat,	// tiles, for ground and walls
		Clamp	// stops at the edge, for cut-outs and sprites
	};

	class Texture
	{
	public:
		explicit Texture(const std::string& path, bool flipVertically = true, TextureWrap wrap = TextureWrap::Repeat);
		static Texture solid(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255);
		// 4 bytes per pixel, red green blue alpha, first row at the bottom
		static Texture fromPixels(const unsigned char* rgba, int width, int height, TextureWrap wrap = TextureWrap::Clamp);
		static Texture fromGrey(const unsigned char* data, int width, int height);
		// an empty RGB texture to draw into
		static Texture renderTarget(int width, int height);
		void resizeTarget(int width, int height); // the picture is lost

		~Texture();
		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;
		Texture(Texture&& other) noexcept;
		Texture& operator=(Texture&& other) noexcept;

		// does nothing if this texture is already on that uint
		void bind(unsigned int unit = 0) const;
		unsigned int id() const { return m_id; }

	private:
		Texture() = default;	// used by the factory functions
		void upload(const unsigned char* data, int width, int height, int channels, TextureWrap wrap = TextureWrap::Repeat);

		unsigned int m_id = 0;
	};
}