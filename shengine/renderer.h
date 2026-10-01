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
		void begin(const Camera& cam, float aspectRatio, const Light& light);	// once per frame
		void draw(const Cube& cube);	// lit
		void draw(const Light& light);	// draws the lamp cube (unlit)
		void setWireframe(bool enabled);

	private:
		void applyMaterial(const Material& material);

		Shader  m_shader;
		Shader  m_lampShader;
		Mesh    m_cubeMesh;
		Texture m_whiteTexture;
	};
}