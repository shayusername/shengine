#include "../include/engine/render_state.h"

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

	void RenderState::resync()
	{
		if (m_depth.test) glEnable(GL_DEPTH_TEST);
		else glDisable(GL_DEPTH_TEST);
		glDepthMask(m_depth.write ? GL_TRUE : GL_FALSE);
		glDepthFunc(static_cast<GLenum>(m_depth.func));
	}
}