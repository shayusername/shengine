#pragma once
#include <string>
#include <glm/glm.hpp>

#include "shader.h"
#include "text.h"

namespace sh
{
	// draws text, owned by the renderer
	class TextRenderer
	{
	public:
		explicit TextRenderer(const std::string& shaderDir);

		void drawWorld(const Text& text, const glm::mat4& view, const glm::mat4& proj);
		void drawUI(const UIText& text, const glm::vec2& screenSize);

	private:
		void drawMesh(const Font& font, const TextMesh& mesh, const glm::mat4& mvp, const glm::vec4& colour);

		Shader m_shader;
	};
}