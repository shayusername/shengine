#pragma once
#include <memory>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include "texture.h"

namespace sh
{
	// an off screen image to draw into
	class Framebuffer
	{
	public:
		Framebuffer(int width, int height);
		~Framebuffer();

		Framebuffer(const Framebuffer&) = delete;
		Framebuffer& operator=(const Framebuffer&) = delete;
		Framebuffer(Framebuffer&& other) noexcept;
		Framebuffer& operator=(Framebuffer&& other) noexcept;

		// does nothing if size is the same, otherwise picture is lost
		void resize(int width, int height);

		int width() const { return m_width; }
		int height() const { return m_height; }
		float aspectRatio() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }

		// what has been drawn
		const std::shared_ptr<Texture>& texture() const { return m_colour; }
		unsigned int id() const { return m_id; }

	private:
		void release();

		unsigned int m_id = 0;
		unsigned int m_depthStencil = 0;
		std::shared_ptr<Texture> m_colour;
		int m_width = 0;
		int m_height = 0;
	};
}