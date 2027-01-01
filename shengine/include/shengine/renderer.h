#pragma once
#include <span>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <optional>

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
#include "render_state.h"
#include "outline.h"
#include "framebuffer.h"
#include "post_process.h"

namespace sh
{
	class Renderer;

	// draws into a framebuffer and goes back to what was there before when it goes out of sope
	class [[nodiscard]] TargetScope
	{
	public:
		TargetScope(Renderer& renderer, const Framebuffer& target);
		~TargetScope();

		TargetScope(const TargetScope&) = delete;
		TargetScope& operator=(const TargetScope&) = delete;

	private:
		Renderer& m_renderer;
		unsigned int m_previous = 0;
		glm::ivec4 m_viewport{ 0 };
		glm::vec2 m_screenSize{ 0.f };
	};

	class Renderer
	{
	public:
		explicit Renderer(const std::string& shaderFolder = "");
		~Renderer();

		// current holds a pointer to the renderer so it can't be copied or moved
		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;

		// the renderer made most recently or null
		static Renderer* current() { return s_current; }

		void clear(const glm::vec4& colour);
		void begin(const Camera& cam, float aspectRatio);
		void begin(const Camera& cam, float aspectRatio, const LightSet& lights);

		// draw objects
		void draw(const GameObject& object);
		void draw(const Mesh& mesh, const Transform& transform = Transform{});
		void draw(const Model& model, const Transform& transform = Transform{});
		void draw(const PointLight& light) { drawLamp(light.position, light.diffuse); }
		void draw(const SpotLight& light) { drawLamp(light.position, light.diffuse); }
		void draw(const InstanceBatch& batch);
		void draw(const Text& text);
		void draw(const Text&&) = delete; // text is drawn later, so it can't be a temporary
		void draw(const UIText& text); // call this last

		// draws everything that was held back, call once a frame before window.endFrame()
		void end();

		// borders, call these after every opaque draw
		void drawOutline(const GameObject& object, const Outline& outline = {});
		void drawOutline(std::span<const GameObject* const> objects, const Outline& outline = {}); // one border around the group
		void drawOutline(const Mesh& mesh, const Transform& transform = Transform{}, const Outline& outline = {});
		void drawOutline(const Model& model, const Transform& transform = Transform{}, const Outline& outline = {});

		void setWireframe(bool enabled);
		const glm::mat4& view() const { return m_view; }

		// face culling is on by default
		void setFaceCulling(bool enabled) { m_faceCulling = enabled; }
		bool faceCulling() const { return m_faceCulling; }

		// changes everything drawn between clear and end on its way to the screen
		PostProcess& postProcess() { return m_post; }
		// shows a framebuffer on the screen
		void drawImage(const Framebuffer& image, Anchor anchor, const glm::vec2& offset, const glm::vec2& size, bool mirrored = false, const PostProcess& effect = {});

		// depth testing
		void setDepthFunc(DepthFunc func);
		DepthFunc depthFunc() const { return m_sceneDepth.func; }

		// temporarily change state
		[[nodiscard]] DepthScope scopedDepth(const DepthState& state) { return DepthScope(m_state, state); }
		[[nodiscard]] StencilScope scopedStencil(const StencilState& state) { return StencilScope(m_state, state); }
		[[nodiscard]] BlendScope scopedBlend(const BlendState& state) { return BlendScope(m_state, state); }
		[[nodiscard]] ColourWriteScope scopedColourWrite(bool write) { return ColourWriteScope(m_state, write); }
		[[nodiscard]] CullScope scopedCull(const CullState& state) { return CullScope(m_state, state); }
		[[nodiscard]] TargetScope scopedTarget(const Framebuffer& target) { return TargetScope(*this, target); }

		// debug view
		void setDepthView(bool on) { m_depthView = on; }
		bool depthView() const { return m_depthView; }

		// near and far clip planes of the camera
		void setClipPlanes(float nearPlane, float farPlane);
		float nearPlane() const { return m_near; }
		float farPlane() const { return m_far; }

	private:
		friend class TargetScope;

		// one mesh to be outlined
		struct OutlineItem
		{
			const Mesh* mesh;
			glm::mat4 model;
			const Texture* cutoutMap; // null unless the material has holes
			float cutoff;
		};

		// an outline that waits for end(), its items are a range of m_queuedItems
		struct QueuedOutline
		{
			std::size_t first;
			std::size_t count;
			Outline outline;
		};

		// something see-through that waits for end(). One of mesh, batch or text is set
		struct Transparent
		{
			float depth = 0.f; // z in view space, more negative is farther away
			const Mesh* mesh = nullptr;
			const InstanceBatch* batch = nullptr;
			const Text* text = nullptr;
			glm::mat4 model{ 1.f };
			Material material;
		};

		void addOutlineItem(const Mesh& mesh, const Material& material, const glm::mat4& model);
		void submitOutline(const Outline& outline);
		void renderOutline(std::span<const OutlineItem> items, const Outline& outline);
		float viewDepth(const glm::vec3& worldPosition) const;
		void flushTransparent();
		void flush();
		void beginScene();
		void resolveScene();
		void drawScreen(const Framebuffer& image, const glm::vec4& rect, bool mirrored, const PostProcess& effect);
		void renderMesh(const Mesh& mesh, const Material& material, const glm::mat4& model);
		void renderBatch(const InstanceBatch& batch);
		void setCamera(const Camera& cam, float aspectRatio);
		void applyMaterial(const Material& material);
		void applyCulling(CullMode mode, bool mirrored);
		void drawMesh(const Mesh& mesh, const Material& material, const glm::mat4& model);
		void drawLamp(const glm::vec3& position, const glm::vec3& diffuse);

		RenderState m_state; // must be first
		DepthState m_sceneDepth = DepthState::opaque();
		bool m_depthView = false;
		bool m_faceCulling = true;
		bool m_wireframe = false;
		float m_near = 0.1f;
		float m_far = 100.f;
		Shader m_shader;
		Shader m_lampShader;
		Shader m_outlineShader;
		Shader m_screenShader;
		unsigned int m_screenVao = 0; // empty but openGL won't draw without one
		PostProcess m_post;
		std::optional<Framebuffer> m_scene; // made the first time an effect is used
		// these are reused so a frame does not allocate
		std::vector<OutlineItem> m_outlineItems;
		std::vector<OutlineItem> m_queuedItems;
		std::vector<QueuedOutline> m_queuedOutlines;
		std::vector<Transparent> m_transparent;
		bool m_warnedNoEnd = false;
		std::shared_ptr<const Mesh> m_cubeMesh;
		Texture m_whiteTexture;
		TextRenderer m_text;
		glm::mat4 m_view{ 1.f };
		glm::mat4 m_proj{ 1.f };
		glm::vec2 m_screenSize{ 0.f };

		// uniform locations which are looked up once
		struct Locations
		{
			int model = -1;
			int normalMatrix = -1;
			int instanced = -1;
			int ambient = -1;
			int diffuse = -1;
			int specular = -1;
			int shininess = -1;
			int opacity = -1;
			int alphaCutoff = -1;
			int twoSided = -1;
			int lampModel = -1;
			int lampColour = -1;
			int outlineModel = -1;
			int outlineOffset = -1;
			int outlineColour = -1;
			int outlineCutoff = -1;
		} m_loc;

		// the material values that the main shader holds
		struct SentMaterial
		{
			glm::vec3 ambient{ 0.f };
			glm::vec3 diffuse{ 0.f };
			glm::vec3 specular{ 0.f };
			float shininess = 0.f;
			float opacity = 0.f;
			float alphaCutoff = 0.f;
			bool twoSided = false;
			bool valid = false;
		} m_sentMaterial;

		inline static Renderer* s_current = nullptr;
	};
}