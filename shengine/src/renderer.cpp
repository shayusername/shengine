#include "shengine/renderer.h"

#include <algorithm>
#include <iostream>

namespace
{
	constexpr float kLampSize = 0.2f;

	// the eight directions an outline is shifted in, each one unit long
	constexpr float kDiagonal = 0.70710678f;
	const glm::vec2 kOutlineDirections[] = {
		{ 1.f, 0.f }, { -1.f, 0.f }, { 0.f, 1.f }, { 0.f, -1.f },
		{ kDiagonal, kDiagonal }, { -kDiagonal, kDiagonal }, { kDiagonal, -kDiagonal }, { -kDiagonal, -kDiagonal }
	};

	// where an object is drawn, shared so an outline always lines up with its object
	glm::mat4 drawMatrix(const sh::GameObject& object)
	{
		sh::Transform drawn = object.transform;
		drawn.position = object.renderPosition();
		return drawn.matrix();
	}

	// the lamp shows the light's hue at full brightness
	glm::vec3 lampColour(const glm::vec3& diffuse)
	{
		const float peak = glm::max(diffuse.r, glm::max(diffuse.g, diffuse.b));
		return peak > 0.f ? diffuse / peak : glm::vec3(0.f);
	}

	// builds the prefix used to address one struct inside a uniform array
	std::string element(const char* array, int index)
	{
		return std::string(array) + "[" + std::to_string(index) + "].";
	}

	// the shader's light arrays are sized from light header so the two can never disagree
	std::string lightLimits()
	{
		return "#define MAX_DIR_LIGHTS " + std::to_string(sh::kMaxDirectionalLights) + "\n"
			"#define MAX_POINT_LIGHTS " + std::to_string(sh::kMaxPointLights) + "\n"
			"#define MAX_SPOT_LIGHTS " + std::to_string(sh::kMaxSpotLights) + "\n";
	}

	// default light
	const sh::LightSet& defaultLights()
	{
		static const sh::LightSet lights = [] {
			sh::DirectionalLight sun;
			sun.direction = glm::vec3(0.f, 0.f, 1.f);
			sun.ambient = glm::vec3(0.9f);
			sun.diffuse = glm::vec3(0.5f);
			sun.specular = glm::vec3(0.5f);

			sh::LightSet set;
			set.directional.push_back(sun);
			return set;
		}();
		return lights;
	}

	int clampCount(std::size_t count, int maxCount)
	{
		return static_cast<int>(std::min(count, static_cast<std::size_t>(maxCount)));
	}
}

namespace sh
{
	Renderer::Renderer(const std::string& shaderFolder)
		: m_shader(Shader::fromName("shader", shaderFolder, lightLimits())), m_lampShader(Shader::fromName("lamp", shaderFolder))
		, m_outlineShader(Shader::fromName("outline", shaderFolder))
		, m_screenShader(Shader::fromName("screen", shaderFolder))
		, m_cubeMesh(primitives::cube()), m_whiteTexture(Texture::solid(255, 255, 255)), m_text(shaderFolder)
	{
		m_shader.use();
		m_shader.setInt("material.diffuseMap", 0);
		m_shader.setInt("material.specularMap", 1);

		m_loc.model = m_shader.location("model");
		m_loc.normalMatrix = m_shader.location("normalMatrix");
		m_loc.instanced = m_shader.location("instanced");
		m_loc.ambient = m_shader.location("material.ambient");
		m_loc.diffuse = m_shader.location("material.diffuse");
		m_loc.specular = m_shader.location("material.specular");
		m_loc.shininess = m_shader.location("material.shininess");
		m_loc.opacity = m_shader.location("material.opacity");
		m_loc.alphaCutoff = m_shader.location("material.alphaCutoff");
		m_loc.twoSided = m_shader.location("material.twoSided");
		m_loc.lampModel = m_lampShader.location("model");
		m_loc.lampColour = m_lampShader.location("lightColour");
		m_loc.outlineModel = m_outlineShader.location("model");
		m_loc.outlineOffset = m_outlineShader.location("offset");
		m_loc.outlineColour = m_outlineShader.location("outlineColour");
		m_loc.outlineCutoff = m_outlineShader.location("alphaCutoff");
		m_outlineShader.use();
		m_outlineShader.setInt("diffuseMap", 0);
		glGenVertexArrays(1, &m_screenVao);
		m_screenShader.use();
		m_screenShader.setInt("image", 0);
		s_current = this;
	}

	Renderer::~Renderer()
	{
		glDeleteVertexArrays(1, &m_screenVao);
		if (s_current == this) s_current = nullptr;
	}

	void Renderer::clear(const glm::vec4& c)
	{
		// with an effect on the frame is drawn off screen until end
		if (m_state.framebuffer() == 0 && m_post.effect != PostEffect::None) beginScene();

		// glClear obeys the write masks, so open all of them for the clear
		DepthState state = m_state.depth();
		state.write = true;
		auto depth = scopedDepth(state);
		auto stencil = scopedStencil(StencilState::disabled());
		auto colour = scopedColourWrite(true);

		glClearColor(c.r, c.g, c.b, c.a);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	}

	void Renderer::setClipPlanes(float nearPlane, float farPlane)
	{
		m_near = nearPlane;
		m_far = farPlane;
	}

	void Renderer::setCamera(const Camera& cam, float aspectRatio)
	{
		m_view = cam.getViewMatrix();
		m_proj = glm::perspective(glm::radians(cam.getZoom()), aspectRatio, m_near, m_far);

		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);
		m_screenSize = glm::vec2(static_cast<float>(viewport[2]), static_cast<float>(viewport[3]));

		m_shader.use();
		m_shader.setMat4("view", m_view);
		m_shader.setMat4("proj", m_proj);
		m_shader.setVec3("viewPos", cam.getPos());

		m_lampShader.use();
		m_lampShader.setMat4("view", m_view);
		m_lampShader.setMat4("proj", m_proj);

		m_outlineShader.use();
		m_outlineShader.setMat4("view", m_view);
		m_outlineShader.setMat4("proj", m_proj);
	}

	void Renderer::begin(const Camera& cam, float aspectRatio)
	{
		begin(cam, aspectRatio, defaultLights());
	}

	void Renderer::begin(const Camera& cam, float aspectRatio, const LightSet& lights)
	{
		// anything still queued belongs to a frame that has already been shown
		if (!m_transparent.empty() || !m_queuedOutlines.empty())
		{
			if (!m_warnedNoEnd) std::cerr << "warning: renderer.end() was not called, so transparent objects, world text and outlines were never drawn\n";
			m_warnedNoEnd = true;
			m_transparent.clear();
			m_queuedOutlines.clear();
			m_queuedItems.clear();
		}

		m_state.setDepth(m_sceneDepth);
		setCamera(cam, aspectRatio);
		m_shader.use();

		// depth view is a debug mode of the main shader
		m_shader.setInt("uShowDepth", m_depthView ? 1 : 0);
		m_shader.setFloat("uNear", m_near);
		m_shader.setFloat("uFar", m_far);

		// anything past the array limits is ignored
		const int numDir = clampCount(lights.directional.size(), kMaxDirectionalLights);
		const int numPoint = clampCount(lights.points.size(), kMaxPointLights);
		const int numSpot = clampCount(lights.spots.size(), kMaxSpotLights);

		m_shader.setInt("numDirLights", numDir);
		m_shader.setInt("numPointLights", numPoint);
		m_shader.setInt("numSpotLights", numSpot);

		for (int i = 0; i < numDir; i++)
		{
			const DirectionalLight& l = lights.directional[i];
			const std::string p = element("dirLights", i);
			m_shader.setVec3(p + "direction", l.direction);
			m_shader.setVec3(p + "ambient", l.ambient);
			m_shader.setVec3(p + "diffuse", l.diffuse);
			m_shader.setVec3(p + "specular", l.specular);
		}

		for (int i = 0; i < numPoint; i++)
		{
			const PointLight& l = lights.points[i];
			const std::string p = element("pointLights", i);
			m_shader.setVec3(p + "position", l.position);
			m_shader.setVec3(p + "ambient", l.ambient);
			m_shader.setVec3(p + "diffuse", l.diffuse);
			m_shader.setVec3(p + "specular", l.specular);
			m_shader.setFloat(p + "constant", l.constant);
			m_shader.setFloat(p + "linear", l.linear);
			m_shader.setFloat(p + "quadratic", l.quadratic);
		}

		for (int i = 0; i < numSpot; i++)
		{
			const SpotLight& l = lights.spots[i];
			const std::string p = element("spotLights", i);
			m_shader.setVec3(p + "position", l.position);
			m_shader.setVec3(p + "direction", l.direction);
			m_shader.setVec3(p + "ambient", l.ambient);
			m_shader.setVec3(p + "diffuse", l.diffuse);
			m_shader.setVec3(p + "specular", l.specular);
			m_shader.setFloat(p + "constant", l.constant);
			m_shader.setFloat(p + "linear", l.linear);
			m_shader.setFloat(p + "quadratic", l.quadratic);
			m_shader.setFloat(p + "cutOff", glm::cos(glm::radians(l.innerAngle)));
			m_shader.setFloat(p + "outerCutOff", glm::cos(glm::radians(l.outerAngle)));
		}
	}

	void Renderer::applyMaterial(const Material& m)
	{
		// uniforms keep their values between draws
		SentMaterial& sent = m_sentMaterial;
		const float opacity = m.isTransparent() ? m.opacity : 1.f;
		const float cutoff = m.blend == BlendMode::Cutout ? m.alphaCutoff : 0.f;
		const bool twoSided = m.cullMode() != CullMode::Back; // the back can be seen so light properly
		if (!sent.valid || sent.ambient != m.ambient || sent.diffuse != m.diffuse || sent.specular != m.specular || sent.shininess != m.shininess
			|| sent.opacity != opacity || sent.alphaCutoff != cutoff || sent.twoSided != twoSided)
		{
			m_shader.setVec3(m_loc.ambient, m.ambient);
			m_shader.setVec3(m_loc.diffuse, m.diffuse);
			m_shader.setVec3(m_loc.specular, m.specular);
			m_shader.setFloat(m_loc.shininess, m.shininess);
			m_shader.setFloat(m_loc.opacity, opacity);
			m_shader.setFloat(m_loc.alphaCutoff, cutoff);
			m_shader.setInt(m_loc.twoSided, twoSided ? 1 : 0);
			sent = { m.ambient, m.diffuse, m.specular, m.shininess, opacity, cutoff, twoSided, true };
		}

		(m.diffuseMap ? *m.diffuseMap : m_whiteTexture).bind(0);
		(m.specularMap ? *m.specularMap : m_whiteTexture).bind(1);
	}

	void Renderer::applyCulling(CullMode mode, bool mirrored)
	{
		CullState state = mode == CullMode::Front ? CullState::frontFaces() : CullState::backFaces();
		state.enabled = m_faceCulling && mode != CullMode::None;

		// a mirrored transform reverses the order of every triangle's corners
		if (mirrored) state.frontFace = FrontFace::Clockwise;

		// only calls openGL if something changed
		m_state.setCull(state);
	}

	float Renderer::viewDepth(const glm::vec3& worldPosition) const
	{
		return (m_view * glm::vec4(worldPosition, 1.f)).z;
	}

	void Renderer::drawMesh(const Mesh& mesh, const Material& material, const glm::mat4& model)
	{
		if (!material.isTransparent())
		{
			renderMesh(mesh, material, model);
			return;
		}

		const float depth = viewDepth(glm::vec3(model * glm::vec4(mesh.centre(), 1.f)));
		m_transparent.push_back({ depth, &mesh, nullptr, nullptr, model, material });
	}

	void Renderer::renderMesh(const Mesh& mesh, const Material& material, const glm::mat4& model)
	{
		m_shader.use();
		m_shader.setMat4(m_loc.model, model);
		m_shader.setMat3(m_loc.normalMatrix, glm::transpose(glm::inverse(glm::mat3(model))));
		applyMaterial(material);
		applyCulling(material.cullMode(), glm::determinant(glm::mat3(model)) < 0.f);
		mesh.draw();
	}

	void Renderer::draw(const GameObject& object)
	{
		if (!object.visible) return;
		drawMesh(object.mesh(), object.material, drawMatrix(object));
	}

	void Renderer::draw(const Mesh& mesh, const Transform& transform)
	{
		drawMesh(mesh, mesh.m_material, transform.matrix());
	}

	void Renderer::draw(const Model& model, const Transform& transform)
	{
		const glm::mat4 matrix = transform.matrix();
		for (const Mesh& mesh : model.meshes()) drawMesh(mesh, mesh.m_material, matrix);
	}

	void Renderer::draw(const InstanceBatch& batch)
	{
		if (batch.empty() || !batch.mesh()) return;

		if (!batch.m_material.isTransparent())
		{
			renderBatch(batch);
			return;
		}

		Transparent item;
		item.depth = viewDepth(batch.centre());
		item.batch = &batch;
		item.material = batch.m_material;
		m_transparent.push_back(std::move(item));
	}

	void Renderer::renderBatch(const InstanceBatch& batch)
	{
		// instanced mode makes the shader read each matrix and colour copy instead of uniforms
		m_shader.use();
		m_shader.setInt(m_loc.instanced, 1);
		applyMaterial(batch.m_material);
		applyCulling(batch.m_material.cullMode(), false);
		batch.draw();
		m_shader.setInt(m_loc.instanced, 0);
	}

	void Renderer::draw(const Text& text)
	{
		if (!text.visible || !text.font) return;

		// text is see-through around its letters, so it is sorted with everything else that is
		Transparent item;
		item.depth = viewDepth(text.transform.position);
		item.text = &text;
		m_transparent.push_back(std::move(item));
	}

	void Renderer::draw(const UIText& text)
	{
		end(); // the screen text has to sit on top of anything still waiting

		auto depth = scopedDepth(DepthState::overlay());
		auto blend = scopedBlend(BlendState::alpha());
		auto cull = scopedCull(CullState::disabled());

		m_text.drawUI(text, m_screenSize);
	}

	void Renderer::end()
	{
		flush();
		if (m_scene && m_state.framebuffer() == m_scene->id()) resolveScene();
	}	

	void Renderer::flush()
	{
		flushTransparent();

		// outlines that show through walls go over the see-through objects too
		for (const QueuedOutline& queued : m_queuedOutlines)
			renderOutline(std::span<const OutlineItem>(m_queuedItems).subspan(queued.first, queued.count), queued.outline);

		m_queuedOutlines.clear();
		m_queuedItems.clear();
		m_state.setCull(CullState::disabled()); // leave openGL as it was found
	}

	void Renderer::flushTransparent()
	{
		if (m_transparent.empty()) return;

		// farthest first. A stable sort keeps the draw order of things at the same depth
		std::stable_sort(m_transparent.begin(), m_transparent.end(), [](const Transparent& a, const Transparent& b) { return a.depth < b.depth; });

		// tested against the solid objects but never written
		auto depth = scopedDepth(DepthState{ true, false, m_sceneDepth.func });
		auto blend = scopedBlend(BlendState::alpha());

		for (const Transparent& item : m_transparent)
		{
			const bool additive = !item.text && item.material.blend == BlendMode::Additive;
			m_state.setBlend(additive ? BlendState::additive() : BlendState::alpha());

			if (item.text)
			{
				m_state.setCull(CullState::disabled()); // text can be read from behind
				m_text.drawWorld(*item.text, m_view, m_proj);
			}
			else if (m_depthView) continue; // they write no depth, so there is nothing to show
			else if (item.mesh) renderMesh(*item.mesh, item.material, item.model);
			else renderBatch(*item.batch);
		}
		m_transparent.clear();
	}

	void Renderer::drawOutline(const GameObject& object, const Outline& outline)
	{
		const GameObject* single = &object;
		drawOutline(std::span<const GameObject* const>(&single, 1), outline);
	}

	void Renderer::drawOutline(std::span<const GameObject* const> objects, const Outline& outline)
	{
		m_outlineItems.clear();
		for (const GameObject* object : objects)
			if (object && object->visible) addOutlineItem(object->mesh(), object->material, drawMatrix(*object));
		submitOutline(outline);
	}

	void Renderer::drawOutline(const Mesh& mesh, const Transform& transform, const Outline& outline)
	{
		m_outlineItems.clear();
		addOutlineItem(mesh, mesh.m_material, transform.matrix());
		submitOutline(outline);
	}

	void Renderer::drawOutline(const Model& model, const Transform& transform, const Outline& outline)
	{
		const glm::mat4 matrix = transform.matrix();
		m_outlineItems.clear();
		for (const Mesh& mesh : model.meshes()) addOutlineItem(mesh, mesh.m_material, matrix);
		submitOutline(outline);
	}

	void Renderer::addOutlineItem(const Mesh& mesh, const Material& material, const glm::mat4& model)
	{
		const bool holes = material.blend == BlendMode::Cutout && material.diffuseMap;
		m_outlineItems.push_back({ &mesh, model, holes ? material.diffuseMap.get() : nullptr, holes ? material.alphaCutoff : 0.f });
	}

	void Renderer::submitOutline(const Outline& outline)
	{
		if (m_outlineItems.empty()) return;

		if (!outline.onTop)
		{
			renderOutline(m_outlineItems, outline);
			return;
		}

		m_queuedOutlines.push_back({ m_queuedItems.size(), m_outlineItems.size(), outline });
		m_queuedItems.insert(m_queuedItems.end(), m_outlineItems.begin(), m_outlineItems.end());
	}

	void Renderer::renderOutline(std::span<const OutlineItem> items, const Outline& outline)
	{
		if (outline.width <= 0.f) return;
		if (m_screenSize.x <= 0.f || m_screenSize.y <= 0.f) return; // minimised window

		// the mask never writes depth
		auto depth = scopedDepth(outline.onTop ? DepthState::overlay() : DepthState{ true, false, DepthFunc::LessEqual });
		auto blend = scopedBlend(BlendState::disabled());
		auto cull = scopedCull(CullState::disabled());
		m_outlineShader.use();

		auto drawItems = [&]
		{
			for (const OutlineItem& item : items)
			{
				(item.cutoutMap ? *item.cutoutMap : m_whiteTexture).bind(0);
				m_outlineShader.setFloat(m_loc.outlineCutoff, item.cutoff);
				m_outlineShader.setMat4(m_loc.outlineModel, item.model);
				item.mesh->draw();
			}
		};

		// pass 1: mark the pixels the shape covers, without drawing any colour
		{
			auto stencil = scopedStencil(StencilState::write(kOutlineStencilBit, kOutlineStencilBit));
			auto colour = scopedColourWrite(false);
			glClear(GL_STENCIL_BUFFER_BIT); // the write mask limits this to the outline bit

			m_outlineShader.setVec2(m_loc.outlineOffset, glm::vec2(0.f));
			drawItems();
		}

		// pass 2: draw shifted copies of the shape, keeping only what falls outside the mark.
		// A depth tested border writes its depth, so see-through objects behind it can't paint over it
		auto borderDepth = scopedDepth(outline.onTop ? DepthState::overlay() : DepthState{ true, true, DepthFunc::LessEqual });
		auto stencil = scopedStencil(StencilState::notEqual(kOutlineStencilBit, kOutlineStencilBit));
		m_outlineShader.setVec3(m_loc.outlineColour, outline.colour);

		const glm::vec2 pixels = 2.f * outline.width / m_screenSize; // the screen is 2 units wide and 2 tall
		for (const glm::vec2& direction : kOutlineDirections)
		{
			m_outlineShader.setVec2(m_loc.outlineOffset, direction * pixels);
			drawItems();
		}
	}

	void Renderer::drawLamp(const glm::vec3& position, const glm::vec3& diffuse)
	{
		glm::mat4 model = glm::translate(glm::mat4(1.f), position);
		model = glm::scale(model, glm::vec3(kLampSize));

		m_lampShader.use();
		m_lampShader.setMat4(m_loc.lampModel, model);
		m_lampShader.setVec3(m_loc.lampColour, lampColour(diffuse));
		applyCulling(CullMode::Back, false);
		m_cubeMesh->draw();
	}

	void Renderer::beginScene()
	{
		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);
		if (viewport[2] <= 0 || viewport[3] <= 0) return; // minimised window

		// follows the window when it is resized
		if (!m_scene) m_scene.emplace(viewport[2], viewport[3]);
		else m_scene->resize(viewport[2], viewport[3]);

		m_state.setTarget(m_scene->id(), { 0, 0, m_scene->width(), m_scene->height() });
	}

	void Renderer::resolveScene()
	{
		m_state.setTarget(0, { 0, 0, m_scene->width(), m_scene->height() });
		{
			// nothing cleared the window's own depth this frame and 3D drawn after end needs it
			auto depth = scopedDepth(DepthState::opaque());
			auto stencil = scopedStencil(StencilState::disabled());
			glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		}

		drawScreen(*m_scene, { -1.f, -1.f, 1.f, 1.f }, false, m_post);
	}

	void Renderer::drawScreen(const Framebuffer& image, const glm::vec4& rect, bool mirrored, const PostProcess& effect)
	{
		auto depth = scopedDepth(DepthState::overlay());
		auto stencil = scopedStencil(StencilState::disabled());
		auto blend = scopedBlend(BlendState::disabled());
		auto cull = scopedCull(CullState::disabled());
		if (m_wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

		int mode = 0;
		std::array<float, 9> kernel = effect.kernel;
		switch (effect.effect)
		{
		case PostEffect::None: break;
		case PostEffect::Invert: mode = 1; break;
		case PostEffect::Greyscale: mode = 2; break;
		case PostEffect::Sharpen: mode = 3; kernel = { -1, -1, -1,  -1, 9, -1,  -1, -1, -1 }; break;
		case PostEffect::Blur:
			mode = 3;
			kernel = { 1, 2, 1,  2, 4, 2,  1, 2, 1 };
			for (float& weight : kernel) weight /= 16.f; // the weights add up to 1 so brightness stays
			break;
		case PostEffect::EdgeDetect: mode = 3; kernel = { 1, 1, 1,  1, -8, 1,  1, 1, 1 }; break;
		case PostEffect::Custom: mode = 3; break;
		}

		m_screenShader.use();
		m_screenShader.setVec4("rect", rect);
		m_screenShader.setInt("mirrored", mirrored ? 1 : 0);
		m_screenShader.setInt("mode", mode);
		m_screenShader.setFloat("strength", effect.strength);
		m_screenShader.setVec2("texelStep", glm::vec2(effect.radius / image.width(), effect.radius / image.height()));
		m_screenShader.setFloats(m_screenShader.location("kernel[0]"), kernel.data(), 9);

		image.texture()->bind(0);
		glBindVertexArray(m_screenVao);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glBindVertexArray(0);

		if (m_wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	}

	void Renderer::drawImage(const Framebuffer& image, Anchor anchor, const glm::vec2& offset, const glm::vec2& size,
		bool mirrored, const PostProcess& effect)
	{
		end(); // like screen text, it sits on top of the scene

		if (image.id() == m_state.framebuffer()) return; // a picture can't be drawn into itself

		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);
		const glm::vec2 screen(static_cast<float>(viewport[2]), static_cast<float>(viewport[3]));
		if (screen.x <= 0.f || screen.y <= 0.f) return;

		// the same placing as UIText
		const glm::vec2 fraction = anchorFraction(anchor);
		const glm::vec2 bottomLeft = fraction * screen + glm::vec2(offset.x, -offset.y) - fraction * size;

		const glm::vec2 from = bottomLeft / screen * 2.f - 1.f;
		const glm::vec2 to = (bottomLeft + size) / screen * 2.f - 1.f;
		drawScreen(image, { from.x, from.y, to.x, to.y }, mirrored, effect);
	}

	TargetScope::TargetScope(Renderer& renderer, const Framebuffer& target) : m_renderer(renderer)
	{
		m_renderer.flush(); // anything waiting belongs to the previous target

		m_previous = m_renderer.m_state.framebuffer();
		glGetIntegerv(GL_VIEWPORT, &m_viewport[0]);
		m_screenSize = m_renderer.m_screenSize;

		m_renderer.m_state.setTarget(target.id(), { 0, 0, target.width(), target.height() });
	}

	TargetScope::~TargetScope()
	{
		m_renderer.flush();
		m_renderer.m_state.setTarget(m_previous, m_viewport);
		m_renderer.m_screenSize = m_screenSize; // screen text is laid out for the window again
	}

	void Renderer::setWireframe(bool enabled)
	{
		glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
		m_wireframe = enabled;
	}

	void Renderer::setDepthFunc(DepthFunc func)
	{
		m_sceneDepth.func = func;
		m_state.setDepth(m_sceneDepth);
	}
}