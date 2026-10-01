#include "renderer.h"

namespace sh
{
	Renderer::Renderer(const std::string& vertexPath, const std::string& fragmentPath)
		: m_shader(Shader::fromFiles(vertexPath, fragmentPath))
		, m_cubeMesh(Mesh::createCube())
		, m_whiteTexture(Texture::solid(255, 255, 255))
	{
		glEnable(GL_DEPTH_TEST);
		m_shader.use();
		m_shader.setInt("tex", 0);
	}

	void Renderer::clear(const glm::vec4& c) const
	{
		glClearColor(c.r, c.g, c.b, c.a);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	void Renderer::begin(const Camera& cam, float aspectRatio)
	{
		m_shader.use();
		m_shader.setMat4("view", cam.getViewMatrix());
		m_shader.setMat4("proj", glm::perspective(glm::radians(cam.getZoom()), aspectRatio, 0.1f, 100.f));
	}

	void Renderer::draw(const Cube& cube)
	{
		m_shader.setMat4("model", cube.transform.matrix());
		m_shader.setVec4("colour", cube.colour);
		(cube.texture ? *cube.texture : m_whiteTexture).bind(0);
		m_cubeMesh.draw();
	}

	void Renderer::setWireframe(bool enabled)
	{
		glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
	}
}