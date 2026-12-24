#include "shengine/render_state.h"

namespace sh
{
	RenderState::RenderState() : m_depth(DepthState::opaque())
	{
		resync();
	}

	void RenderState::setDepth(const DepthState& state)
	{
		// only send what changed to openGL
		if (state.test != m_depth.test)
		{
			if (state.test) glEnable(GL_DEPTH_TEST);
			else glDisable(GL_DEPTH_TEST);
		}
		if (state.write != m_depth.write) glDepthMask(state.write ? GL_TRUE : GL_FALSE);
		if (state.func != m_depth.func) glDepthFunc(static_cast<GLenum>(state.func));

		m_depth = state;
	}

	void RenderState::setStencil(const StencilState& state)
	{
		if (state.test != m_stencil.test)
		{
			if (state.test) glEnable(GL_STENCIL_TEST);
			else glDisable(GL_STENCIL_TEST);
		}
		if (state.writeMask != m_stencil.writeMask) glStencilMask(state.writeMask);
		if (state.func != m_stencil.func || state.ref != m_stencil.ref || state.readMask != m_stencil.readMask)
			glStencilFunc(static_cast<GLenum>(state.func), state.ref, state.readMask);
		if (state.stencilFail != m_stencil.stencilFail || state.depthFail != m_stencil.depthFail || state.pass != m_stencil.pass)
			glStencilOp(static_cast<GLenum>(state.stencilFail), static_cast<GLenum>(state.depthFail), static_cast<GLenum>(state.pass));

		m_stencil = state;
	}

	void RenderState::setColourWrite(bool write)
	{
		if (write == m_colourWrite) return;

		const GLboolean value = write ? GL_TRUE : GL_FALSE;
		glColorMask(value, value, value, value);
		m_colourWrite = write;
	}

	void RenderState::resync()
	{
		if (m_depth.test) glEnable(GL_DEPTH_TEST);
		else glDisable(GL_DEPTH_TEST);
		glDepthMask(m_depth.write ? GL_TRUE : GL_FALSE);
		glDepthFunc(static_cast<GLenum>(m_depth.func));

		if (m_stencil.test) glEnable(GL_STENCIL_TEST);
		else glDisable(GL_STENCIL_TEST);
		glStencilMask(m_stencil.writeMask);
		glStencilFunc(static_cast<GLenum>(m_stencil.func), m_stencil.ref, m_stencil.readMask);
		glStencilOp(static_cast<GLenum>(m_stencil.stencilFail), static_cast<GLenum>(m_stencil.depthFail), static_cast<GLenum>(m_stencil.pass));

		const GLboolean colour = m_colourWrite ? GL_TRUE : GL_FALSE;
		glColorMask(colour, colour, colour, colour);
	}
}