#pragma once
#include <glm/glm.hpp>
#include <string>

#include "camera.h"
#include "cube.h"
#include "mesh.h"
#include "shader.h"
#include "texture.h"

namespace sh
{
	// requires a live OpenGL context, so create a Window first.
	class Renderer
	{
	public:
		Renderer(const std::string& vertexPath = "shaders/shader.vs", const std::string& fragmentPath = "shaders/shader.fs");

		void clear(const glm::vec4& color) const;
		void begin(const Camera& cam, float aspectRatio);	// call once per frame before draw()
		void draw(const Cube& cube);
		void setWireframe(bool enabled);

	private:
		Shader  m_shader;
		Mesh    m_cubeMesh;		// one mesh shared by every cube
		Texture m_whiteTexture;	// bound for untextured cubes so the shader needs no branch
	};
}