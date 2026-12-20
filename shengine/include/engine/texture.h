#pragma once
#include <string>
#include <glad/glad.h>

namespace sh
{
	class Texture
	{
	public:
		explicit Texture(const std::string& path, bool flipVertically = true);
		static Texture solid(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255);
		static Texture fromGrey(const unsigned char* data, int width, int height);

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
		void upload(const unsigned char* data, int width, int height, int channels);

		unsigned int m_id = 0;
	};
}