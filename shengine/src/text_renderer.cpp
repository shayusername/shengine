#include "../include/engine/text_renderer.h"

namespace sh
{
	TextRenderer::TextRenderer(const std::string& shaderDir) : m_shader(Shader::fromFiles(shaderDir + "text.vs", shaderDir + "text.fs"))
	{
		m_shader.use();
		m_shader.setInt("text", 0);
	}

	void TextRenderer::drawMesh(const Font& font, const TextMesh& mesh, const glm::mat4& mvp, const glm::vec4& colour)
	{
		m_shader.use();
		m_shader.setMat4("mvp", mvp);
		m_shader.setVec4("textColour", colour);
		font.atlas().bind(0);
		mesh.draw();
	}

	void TextRenderer::drawWorld(const Text& text, const glm::mat4& view, const glm::mat4& proj)
	{
		if (!text.visible || !text.font) return;

		const TextMesh& mesh = text.mesh();
		if (mesh.empty()) return;

		const glm::vec2 pivot = mesh.boundsMin() + anchorFraction(text.anchor) * (mesh.boundsMax() - mesh.boundsMin());

		glm::mat4 model;
		if (text.billboard)
		{
			// the view matrix's rotation turns the world into the camera's frame
			model = glm::translate(glm::mat4(1.f), text.transform.position)
				* glm::mat4(glm::transpose(glm::mat3(view)))
				* glm::scale(glm::mat4(1.f), text.transform.scale);
		}
		else
		{
			model = text.transform.matrix();
		}

		// pixels -> world units: at scale 1, one line is 1 unit tall. Then shift so the pivot sits at the origin.
		model = glm::scale(model, glm::vec3(1.f / text.font->lineHeight()));
		model = glm::translate(model, glm::vec3(-pivot, 0.f));

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);

		drawMesh(*text.font, mesh, proj * view * model, text.colour);

		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
	}

	void TextRenderer::drawUI(const UIText& text, const glm::vec2& screenSize)
	{
		if (!text.visible || !text.font) return;
		if (screenSize.x <= 0.f || screenSize.y <= 0.f) return; // minimised window

		const TextMesh& mesh = text.mesh();
		if (mesh.empty()) return;

		// the same fraction picks a point on the screen and a point on the text, then lines them up
		const glm::vec2 f = anchorFraction(text.anchor);
		const glm::vec2 pivot = mesh.boundsMin() + f * (mesh.boundsMax() - mesh.boundsMin());

		// this projection has y pointing up, but UIText's offset points down, so flip its y
		glm::vec2 origin = f * screenSize + glm::vec2(text.offset.x, -text.offset.y) - pivot * text.scale;
		origin = glm::round(origin); // whole pixels keep glyph edges sharp

		const glm::mat4 proj = glm::ortho(0.f, screenSize.x, 0.f, screenSize.y);
		glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(origin, 0.f));
		model = glm::scale(model, glm::vec3(text.scale, text.scale, 1.f));

		glDisable(GL_DEPTH_TEST); // UI is always on top
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		drawMesh(*text.font, mesh, proj * model, text.colour);

		glDisable(GL_BLEND);
		glEnable(GL_DEPTH_TEST);
	}
}