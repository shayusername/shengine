#pragma once
#include <string>
#include <glm/glm.hpp>

#include "camera.h"
#include "game_object.h"
#include "primitives.h"
#include "light.h"
#include "mesh.h"
#include "shader.h"
#include "texture.h"
#include "material.h"
#include "model.h"
#include "text.h"
#include "text_renderer.h"
#include "instance_batch.h"

namespace sh
{
	class Renderer
	{
	public:
		explicit Renderer(const std::string& shaderDir = "shaders/");

		void clear(const glm::vec4& colour) const;
		void begin(const Camera& cam, float aspectRatio);
		void begin(const Camera& cam, float aspectRatio, const LightSet& lights);

		void draw(const GameObject& object);
		void draw(const Mesh& mesh, const Transform& transform = Transform{});
		void draw(const Model& model, const Transform& transform = Transform{});
		void draw(const PointLight& light) { drawLamp(light.position, light.diffuse); }
		void draw(const SpotLight& light) { drawLamp(light.position, light.diffuse); }
		void draw(const InstanceBatch& batch);
		void draw(const Text& text) { m_text.drawWorld(text, m_view, m_proj); }
		void draw(const UIText& text) { m_text.drawUI(text, m_screenSize); } // call this last
		void setWireframe(bool enabled);
		const glm::mat4& view() const { return m_view; }

	private:
		void setCamera(const Camera& cam, float aspectRatio);
		void applyMaterial(const Material& material);
		void drawMesh(const Mesh& mesh, const Material& material, const glm::mat4& model);
		void drawLamp(const glm::vec3& position, const glm::vec3& diffuse);

		Shader m_shader;
		Shader m_lampShader;
		std::shared_ptr<const Mesh> m_cubeMesh;
		Texture m_whiteTexture;
		TextRenderer m_text;
		glm::mat4 m_view{ 1.f };
		glm::mat4 m_proj{ 1.f };
		glm::vec2 m_screenSize{ 0.f };
	};
}