#pragma once
#include <string>
#include <glm/glm.hpp>

#include "camera.h"
#include "cube.h"
#include "light.h"
#include "mesh.h"
#include "shader.h"
#include "texture.h"
#include "material.h"

namespace sh
{
	class Renderer
	{
	public:
		explicit Renderer(const std::string& shaderDir = "shaders/");

		void clear(const glm::vec4& colour) const;

		// call once per frame
		void begin(const Camera& cam, float aspectRatio, const DirectionalLight& light);
		void begin(const Camera& cam, float aspectRatio, const PointLight& light);
		void begin(const Camera& cam, float aspectRatio, const SpotLight& light);

		void draw(const Cube& cube); // lit
		void draw(const PointLight& light);
		void draw(const SpotLight& light);
		void setWireframe(bool enabled);

	private:
		void setCamera(const Camera& cam, float aspectRatio);
		void applyMaterial(const Material& material);
		void drawLamp(const glm::vec3& position, const glm::vec3& diffuse);

		Shader  m_shader;
		Shader  m_lampShader;
		Mesh    m_cubeMesh;
		Texture m_whiteTexture;
	};
}