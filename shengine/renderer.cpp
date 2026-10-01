#include "renderer.h"

namespace
{
	constexpr float kLampSize = 0.2f;
}

namespace sh
{
	Renderer::Renderer(const std::string& shaderDir)
		: m_shader(Shader::fromFiles(shaderDir + "shader.vs", shaderDir + "shader.fs"))
		, m_lampShader(Shader::fromFiles(shaderDir + "lamp.vs", shaderDir + "lamp.fs"))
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

	void Renderer::begin(const Camera& cam, float aspectRatio, const Light& light)
	{
		const glm::mat4 view = cam.getViewMatrix();
		const glm::mat4 proj = glm::perspective(glm::radians(cam.getZoom()), aspectRatio, 0.1f, 100.f);

		// uniforms belong to a shader program, so each shader gets its own copy
		m_shader.use();
		m_shader.setMat4("view", view);
		m_shader.setMat4("proj", proj);
		m_shader.setVec3("viewPos", cam.getPos());
		m_shader.setVec3("lightPos", light.position);
		m_shader.setVec3("lightColour", light.colour);
		m_shader.setFloat("ambientStrength", light.ambientStrength);
		m_shader.setFloat("specularStrength", light.specularStrength);

		m_lampShader.use();
		m_lampShader.setMat4("view", view);
		m_lampShader.setMat4("proj", proj);
	}

	void Renderer::draw(const Cube& cube)
	{
		const glm::mat4 model = cube.transform.matrix();

		m_shader.use();		// now required: with two shaders we can't assume which one is active
		m_shader.setMat4("model", model);
		m_shader.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
		m_shader.setVec4("colour", cube.colour);
		m_shader.setFloat("shininess", cube.shininess);
		(cube.texture ? *cube.texture : m_whiteTexture).bind(0);
		m_cubeMesh.draw();
	}

	void Renderer::draw(const Light& light)
	{
		glm::mat4 model = glm::translate(glm::mat4(1.f), light.position);
		model = glm::scale(model, glm::vec3(kLampSize));

		m_lampShader.use();
		m_lampShader.setMat4("model", model);
		m_lampShader.setVec3("lightColour", light.colour);
		m_cubeMesh.draw();
	}

	void Renderer::setWireframe(bool enabled)
	{
		glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
	}
}