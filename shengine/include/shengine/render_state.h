#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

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

	// how the reference value is compared with the value already in the stencil buffer
	enum class StencilFunc : GLenum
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

	// what happens to the stored value
	enum class StencilOp : GLenum
	{
		Keep = GL_KEEP,
		Zero = GL_ZERO,
		Replace = GL_REPLACE,	// store the reference value
		Increment = GL_INCR,
		IncrementWrap = GL_INCR_WRAP,
		Decrement = GL_DECR,
		DecrementWrap = GL_DECR_WRAP,
		Invert = GL_INVERT
	};

	// the engine keeps the top bit for outlines, games are free to use the other seven
	inline constexpr GLuint kOutlineStencilBit = 0x80;
	inline constexpr GLuint kUserStencilBits = 0x7F;

	// the stencil settings as plain data
	struct StencilState
	{
		bool test = false;
		StencilFunc func = StencilFunc::Always;
		int ref = 0;
		GLuint readMask = 0xFF;		// bits that take part in the comparison
		GLuint writeMask = 0xFF;	// bits that can be changed (this also limits glClear)
		StencilOp stencilFail = StencilOp::Keep;
		StencilOp depthFail = StencilOp::Keep;
		StencilOp pass = StencilOp::Keep;

		// presets for common jobs
		static StencilState disabled() { return {}; }

		// store ref wherever a fragment is visible
		static StencilState write(int ref, GLuint bits = kUserStencilBits)
		{
			return { true, StencilFunc::Always, ref, bits, bits, StencilOp::Keep, StencilOp::Keep, StencilOp::Replace };
		}

		// draw only where the buffer holds ref, without changing it
		static StencilState equal(int ref, GLuint bits = kUserStencilBits)
		{
			return { true, StencilFunc::Equal, ref, bits, 0 };
		}

		// draw only where the buffer does not hold ref, without changing it
		static StencilState notEqual(int ref, GLuint bits = kUserStencilBits)
		{
			return { true, StencilFunc::NotEqual, ref, bits, 0 };
		}

		bool operator==(const StencilState&) const = default;
	};

	// what the new (source) and existing (destination) colours are multiplied by
	enum class BlendFactor : GLenum
	{
		Zero = GL_ZERO,
		One = GL_ONE,
		SrcColour = GL_SRC_COLOR,
		OneMinusSrcColour = GL_ONE_MINUS_SRC_COLOR,
		DstColour = GL_DST_COLOR,
		OneMinusDstColour = GL_ONE_MINUS_DST_COLOR,
		SrcAlpha = GL_SRC_ALPHA,
		OneMinusSrcAlpha = GL_ONE_MINUS_SRC_ALPHA,
		DstAlpha = GL_DST_ALPHA,
		OneMinusDstAlpha = GL_ONE_MINUS_DST_ALPHA
	};

	// how the two multiplied colours are combined
	enum class BlendEquation : GLenum
	{
		Add = GL_FUNC_ADD,
		Subtract = GL_FUNC_SUBTRACT,
		ReverseSubtract = GL_FUNC_REVERSE_SUBTRACT,
		Min = GL_MIN,
		Max = GL_MAX
	};

	// the blend settings as plain data, the defaults are openGL's own
	struct BlendState
	{
		bool enabled = false;
		BlendFactor srcColour = BlendFactor::One;
		BlendFactor dstColour = BlendFactor::Zero;
		BlendFactor srcAlpha = BlendFactor::One;
		BlendFactor dstAlpha = BlendFactor::Zero;
		BlendEquation equation = BlendEquation::Add;

		// presets for common jobs
		static BlendState disabled() { return {}; }

		// mix by the source's alpha: glass, smoke, text
		static BlendState alpha()
		{
			return { true, BlendFactor::SrcAlpha, BlendFactor::OneMinusSrcAlpha, BlendFactor::One, BlendFactor::OneMinusSrcAlpha };
		}

		// add light on top: fire, sparks, glows
		static BlendState additive()
		{
			return { true, BlendFactor::SrcAlpha, BlendFactor::One, BlendFactor::Zero, BlendFactor::One };
		}

		bool operator==(const BlendState&) const = default;
	};

	// which side of a triangle is thrown away
	enum class CullFace : GLenum
	{
		Back = GL_BACK,
		Front = GL_FRONT
	};

	// the order of the corners that makes a side the front
	enum class FrontFace : GLenum
	{
		CounterClockwise = GL_CCW,
		Clockwise = GL_CW
	};

	// the face culling settings as plain data
	struct CullState
	{
		bool enabled = false;
		CullFace face = CullFace::Back;
		FrontFace frontFace = FrontFace::CounterClockwise;

		// presets
		static CullState disabled() { return {}; }
		static CullState backFaces() { return { true, CullFace::Back }; }
		static CullState frontFaces() { return { true, CullFace::Front }; }

		bool operator==(const CullState&) const = default;
	};

	class RenderState
	{
	public:
		RenderState();

		void setDepth(const DepthState& state);
		const DepthState& depth() const { return m_depth; }

		void setStencil(const StencilState& state);
		const StencilState& stencil() const { return m_stencil; }

		void setBlend(const BlendState& state);
		const BlendState& blend() const { return m_blend; }

		// whether draws and clears change the colour buffer
		void setColourWrite(bool write);
		bool colourWrite() const { return m_colourWrite; }

		// which framebuffer is drawn into and the part of it that is used
		void setTarget(unsigned int framebuffer, const glm::ivec4& viewport);
		unsigned int framebuffer() const { return m_framebuffer; }

		void setCull(const CullState& state);
		const CullState& cull() const { return m_cull; }

		// resend the settings to openGL
		void resync();

	private:
		DepthState m_depth;
		StencilState m_stencil;
		BlendState m_blend;
		CullState m_cull;
		bool m_colourWrite = true;
		unsigned int m_framebuffer = 0;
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

	// the same as DepthScope, for the stencil settings
	class [[nodiscard]] StencilScope
	{
	public:
		StencilScope(RenderState& state, const StencilState& temporary) : m_state(state), m_previous(state.stencil())
		{
			m_state.setStencil(temporary);
		}
		~StencilScope() { m_state.setStencil(m_previous); }

		StencilScope(const StencilScope&) = delete;
		StencilScope& operator=(const StencilScope&) = delete;

	private:
		RenderState& m_state;
		StencilState m_previous;
	};

	// the same again, for blending
	class [[nodiscard]] BlendScope
	{
	public:
		BlendScope(RenderState& state, const BlendState& temporary) : m_state(state), m_previous(state.blend())
		{
			m_state.setBlend(temporary);
		}
		~BlendScope() { m_state.setBlend(m_previous); }

		BlendScope(const BlendScope&) = delete;
		BlendScope& operator=(const BlendScope&) = delete;

	private:
		RenderState& m_state;
		BlendState m_previous;
	};

	// the same again, for colour writes
	class [[nodiscard]] ColourWriteScope
	{
	public:
		ColourWriteScope(RenderState& state, bool temporary) : m_state(state), m_previous(state.colourWrite())
		{
			m_state.setColourWrite(temporary);
		}
		~ColourWriteScope() { m_state.setColourWrite(m_previous); }

		ColourWriteScope(const ColourWriteScope&) = delete;
		ColourWriteScope& operator=(const ColourWriteScope&) = delete;

	private:
		RenderState& m_state;
		bool m_previous;
	};

	// the same again, for face culling
	class [[nodiscard]] CullScope
	{
	public:
		CullScope(RenderState& state, const CullState& temporary) : m_state(state), m_previous(state.cull())
		{
			m_state.setCull(temporary);
		}
		~CullScope() { m_state.setCull(m_previous); }

		CullScope(const CullScope&) = delete;
		CullScope& operator=(const CullScope&) = delete;

	private:
		RenderState& m_state;
		CullState m_previous;
	};
}