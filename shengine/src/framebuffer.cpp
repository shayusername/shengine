#include "shengine/framebuffer.h"

namespace sh
{
	sh::Framebuffer::Framebuffer(int width, int height) : m_width(std::max(width, 1)), m_height(std::max(height, 1))
	{
		GLint previous = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);

		glGenFramebuffers(1, &m_id);
		glBindFramebuffer(GL_FRAMEBUFFER, m_id);

		// colour goes into a texture because it is read back
		m_colour = std::make_shared<Texture>(Texture::renderTarget(m_width, m_height));
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_colour->id(), 0);
		
		// depth and stencil are only ever used by openGL
		glGenRenderbuffers(1, &m_depthStencil);
		glBindRenderbuffer(GL_RENDERBUFFER, m_depthStencil);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_width, m_height);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_depthStencil);

		const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous));

		if (status != GL_FRAMEBUFFER_COMPLETE)
		{
			// the destructor doesn't run if a constructor throws
			release();
			throw std::runtime_error("framebuffer is not complete, status " + std::to_string(status));
		}
	}

	Framebuffer::~Framebuffer() { release(); }

	Framebuffer::Framebuffer(Framebuffer&& o) noexcept : m_id(std::exchange(o.m_id, 0)), m_depthStencil(std::exchange(o.m_depthStencil, 0)), m_colour(std::move(o.m_colour)), m_width(o.m_width), m_height(o.m_height) {}

	Framebuffer& Framebuffer::operator=(Framebuffer&& other) noexcept
	{
		if (this != &other)
		{
			release();
			m_id = std::exchange(other.m_id, 0);
			m_depthStencil = std::exchange(other.m_depthStencil, 0);
			m_colour = std::move(other.m_colour);
			m_width = other.m_width;
			m_height = other.m_height;
		}
		return *this;
	}

	void Framebuffer::resize(int width, int height)
	{
		width = std::max(width, 1);
		height = std::max(height, 1);
		if (width == m_width && height == m_height) return;

		m_width = width;
		m_height = height;

		// the attachments stay attached so only their storage is replaced
		m_colour->resizeTarget(width, height);
		glBindRenderbuffer(GL_RENDERBUFFER, m_depthStencil);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
	}

	void Framebuffer::release()
	{
		glDeleteFramebuffers(1, &m_id);
		glDeleteRenderbuffers(1, &m_depthStencil);
		m_id = m_depthStencil = 0;
	}
}