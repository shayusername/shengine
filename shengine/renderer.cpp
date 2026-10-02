#include "renderer.h"

namespace
{
	constexpr float kLampSize = 0.2f;

	// must match the numbers the fragment shader checks for lightType
	constexpr int kDirectional = 0;
	constexpr int kPoint = 1;
	constexpr int kSpot = 2;

	// the lamp shows the light's hue at full brightness
	glm::vec3 lampColour(const glm::vec3& diffuse)
	{
		const float peak = glm::max(diffuse.r, glm::max(diffuse.g, diffuse.b));
		return peak > 0.f ? diffuse / peak : glm::vec3(0.f);
	}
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
		m_shader.setInt("material.diffuseMap", 0);
		m_shader.setInt("material.specularMap", 1);
	}

	void Renderer::clear(const glm::vec4& c) const
	{
		glClearColor(c.r, c.g, c.b, c.a);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	void Renderer::setCamera(const Camera& cam, float aspectRatio)
	{
		const glm::mat4 view = cam.getViewMatrix();
		const glm::mat4 proj = glm::perspective(glm::radians(cam.getZoom()), aspectRatio, 0.1f, 100.f);

		m_shader.use();
		m_shader.setMat4("view", view);
		m_shader.setMat4("proj", proj);
		m_shader.setVec3("viewPos", cam.getPos());

		m_lampShader.use();
		m_lampShader.setMat4("view", view);
		m_lampShader.setMat4("proj", proj);
	}

	void Renderer::begin(const Camera& cam, float aspectRatio, const DirectionalLight& light)
	{
		setCamera(cam, aspectRatio);

		m_shader.use();		// setCamera left the lamp shader active
		m_shader.setInt("lightType", kDirectional);
		m_shader.setVec3("dirLight.direction", light.direction);
		m_shader.setVec3("dirLight.ambient", light.ambient);
		m_shader.setVec3("dirLight.diffuse", light.diffuse);
		m_shader.setVec3("dirLight.specular", light.specular);
	}

	void Renderer::begin(const Camera& cam, float aspectRatio, const PointLight& light)
	{
		setCamera(cam, aspectRatio);

		m_shader.use();
		m_shader.setInt("lightType", kPoint);
		m_shader.setVec3("pointLight.position", light.position);
		m_shader.setVec3("pointLight.ambient", light.ambient);
		m_shader.setVec3("pointLight.diffuse", light.diffuse);
		m_shader.setVec3("pointLight.specular", light.specular);
		m_shader.setFloat("pointLight.constant", light.constant);
		m_shader.setFloat("pointLight.linear", light.linear);
		m_shader.setFloat("pointLight.quadratic", light.quadratic);
	}

	void Renderer::begin(const Camera& cam, float aspectRatio, const SpotLight& light)
	{
		setCamera(cam, aspectRatio);

		m_shader.use();
		m_shader.setInt("lightType", kSpot);
		m_shader.setVec3("spotLight.position", light.position);
		m_shader.setVec3("spotLight.direction", light.direction);
		m_shader.setVec3("spotLight.ambient", light.ambient);
		m_shader.setVec3("spotLight.diffuse", light.diffuse);
		m_shader.setVec3("spotLight.specular", light.specular);
		m_shader.setFloat("spotLight.constant", light.constant);
		m_shader.setFloat("spotLight.linear", light.linear);
		m_shader.setFloat("spotLight.quadratic", light.quadratic);

		// the shader compares cosines, so convert the angles once here instead of per fragment
		m_shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(light.innerAngle)));
		m_shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(light.outerAngle)));
	}

	void Renderer::applyMaterial(const Material& m)
	{
		m_shader.setVec3("material.ambient", m.ambient);
		m_shader.setVec3("material.diffuse", m.diffuse);
		m_shader.setVec3("material.specular", m.specular);
		m_shader.setFloat("material.shininess", m.shininess);

		(m.diffuseMap ? *m.diffuseMap : m_whiteTexture).bind(0);
		(m.specularMap ? *m.specularMap : m_whiteTexture).bind(1);
	}

	void Renderer::draw(const Cube& cube)
	{
		const glm::mat4 model = cube.transform.matrix();

		m_shader.use();
		m_shader.setMat4("model", model);
		m_shader.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
		applyMaterial(cube.material);
		m_cubeMesh.draw();
	}

	void Renderer::drawLamp(const glm::vec3& position, const glm::vec3& diffuse)
	{
		glm::mat4 model = glm::translate(glm::mat4(1.f), position);
		model = glm::scale(model, glm::vec3(kLampSize));

		m_lampShader.use();
		m_lampShader.setMat4("model", model);
		m_lampShader.setVec3("lightColour", lampColour(diffuse));
		m_cubeMesh.draw();
	}

	void Renderer::draw(const PointLight& light) { drawLamp(light.position, light.diffuse); }
	void Renderer::draw(const SpotLight& light) { drawLamp(light.position, light.diffuse); }

	void Renderer::setWireframe(bool enabled)
	{
		glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
	}
}