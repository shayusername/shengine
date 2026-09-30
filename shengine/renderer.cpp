#include "renderer.h"

namespace
{
	constexpr const char* kVertexSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;

void main()
{
	TexCoord = aTexCoord;
	gl_Position = proj * view * model * vec4(aPos, 1.0);
}
)glsl";

	constexpr const char* kFragmentSource = R"glsl(
#version 330 core
in vec2 TexCoord;
out vec4 FragColour;

uniform sampler2D tex;
uniform vec4 colour;

void main()
{
	FragColour = texture(tex, TexCoord) * colour;
}
)glsl";
}

namespace sh
{
	Renderer::Renderer()
		: m_shader(kVertexSource, kFragmentSource)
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

	void Renderer::begin(const camera& cam, float aspectRatio)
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