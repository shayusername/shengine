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

	void RenderState::setBlend(const BlendState& state)
	{
		if (state.enabled != m_blend.enabled)
		{
			if (state.enabled) glEnable(GL_BLEND);
			else glDisable(GL_BLEND);
		}
		if (state.srcColour != m_blend.srcColour || state.dstColour != m_blend.dstColour || state.srcAlpha != m_blend.srcAlpha || state.dstAlpha != m_blend.dstAlpha)
			glBlendFuncSeparate(static_cast<GLenum>(state.srcColour), static_cast<GLenum>(state.dstColour), static_cast<GLenum>(state.srcAlpha), static_cast<GLenum>(state.dstAlpha));
		if (state.equation != m_blend.equation) glBlendEquation(static_cast<GLenum>(state.equation));

		m_blend = state;
	}

	void RenderState::setColourWrite(bool write)
	{
		if (write == m_colourWrite) return;

		const GLboolean value = write ? GL_TRUE : GL_FALSE;
		glColorMask(value, value, value, value);
		m_colourWrite = write;
	}

	void RenderState::setTarget(unsigned int framebuffer, const glm::ivec4& viewport)
	{
		// it changes a few times a frame and a deleted framebuffer id can be reused
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glViewport(viewport.x, viewport.y, viewport.z, viewport.w);
		m_framebuffer = framebuffer;
	}

	void RenderState::setCull(const CullState& state)
	{
		if (state.enabled != m_cull.enabled)
		{
			if (state.enabled) glEnable(GL_CULL_FACE);
			else glDisable(GL_CULL_FACE);
		}
		if (state.face != m_cull.face) glCullFace(static_cast<GLenum>(state.face));
		// sent even while culling is off
		if (state.frontFace != m_cull.frontFace) glFrontFace(static_cast<GLenum>(state.frontFace));

		m_cull = state;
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

		if (m_blend.enabled) glEnable(GL_BLEND);
		else glDisable(GL_BLEND);
		glBlendFuncSeparate(static_cast<GLenum>(m_blend.srcColour), static_cast<GLenum>(m_blend.dstColour), static_cast<GLenum>(m_blend.srcAlpha), static_cast<GLenum>(m_blend.dstAlpha));
		glBlendEquation(static_cast<GLenum>(m_blend.equation));

		const GLboolean colour = m_colourWrite ? GL_TRUE : GL_FALSE;
		glColorMask(colour, colour, colour, colour);

		if (m_cull.enabled) glEnable(GL_CULL_FACE);
		else glDisable(GL_CULL_FACE);
		glCullFace(static_cast<GLenum>(m_cull.face));
		glFrontFace(static_cast<GLenum>(m_cull.frontFace));
		glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
	}
}