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
#include "model.h"

namespace sh
{
	class Renderer
	{
	public:
		explicit Renderer(const std::string& shaderDir = "shaders/");

		void clear(const glm::vec4& colour) const;
		void begin(const Camera& cam, float aspectRatio);
		void begin(const Camera& cam, float aspectRatio, const LightSet& lights);

		void draw(const Cube& cube);
		void draw(const Mesh& mesh, const Transform& transform = Transform{});
		void draw(const Model& model, const Transform& transform = Transform{});
		void draw(const PointLight& light);
		void draw(const SpotLight& light);
		void setWireframe(bool enabled);

	private:
		void setCamera(const Camera& cam, float aspectRatio);
		void applyMaterial(const Material& material);
		void drawMesh(const Mesh& mesh, const Material& material, const glm::mat4& model);
		void drawLamp(const glm::vec3& position, const glm::vec3& diffuse);

		Shader  m_shader;
		Shader  m_lampShader;
		Mesh    m_cubeMesh;
		Texture m_whiteTexture;
	};
}