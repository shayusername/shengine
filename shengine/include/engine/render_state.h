#pragma once
#include <glad/glad.h>

namespace sh
{
	// how a fragment's depth is compared with pre-existing fragments in the depth buffer
	enum class DepthFunc : GLenum
	{
		Never = GL_NEVER,
		Less = GL_LESS,
		Equal = GL_EQUAL,
		LessEqual = GL_LEQUAL,
		Greater = GL_GREATER,
		NotEqual = GL_NOTEQUAL,
		GreaterEqual = GL_GEQUAL,
		Always = GL_ALWAYS
	};

	// the three depth settings as plain data
	struct DepthState
	{
		bool test = true; // compare against depth buffer?
		bool write = true; // store passing fragment's depth in it?
		DepthFunc func = DepthFunc::Less;

		// presets for common jobs
		static DepthState opaque() { return {}; }
		static DepthState transparent() { return { true, false, DepthFunc::Less }; }
		static DepthState overlay() { return { false, false, DepthFunc::Less }; }

		bool operator==(const DepthState&) const = default;
	};

	class RenderState
	{
	public:
		RenderState();

		void setDepth(const DepthState& state);
		const DepthState& depth() const { return m_depth; }

		// resend the settings to openGL
		void resync();

	private:
		DepthState m_depth;
	};

	// swithces to a depth state and stores the previous one when it goes out of scope
	class [[nodiscard]] DepthScope
	{
	public:
		DepthScope(RenderState& state, const DepthState& temporary) : m_state(state), m_previous(state.depth())
		{
			m_state.setDepth(temporary);
		}
		~DepthScope() { m_state.setDepth(m_previous); }

		DepthScope(const DepthScope&) = delete;
		DepthScope& operator=(const DepthScope&) = delete;

	private:
		RenderState& m_state;
		DepthState m_previous;
	};
}