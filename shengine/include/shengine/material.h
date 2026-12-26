#pragma once
#include <glm/glm.hpp>
#include <utility>
#include <memory>

#include "texture.h"

namespace sh
{
	// what a material's alpha is used for
	enum class BlendMode
	{
		Opaque,		// alpha is ignored
		Cutout,		// fragments below alphaCutoff are thrown away: grass, leaves, fences
		Alpha,		// mixed with what is behind: glass, smoke
		Additive	// added to what is behind: fire, glows
	};

	// which sides of a material's triangles are thrown away
	enum class CullMode
	{
		Auto,	// back for opaque materials
		Back,   // the standard choice for closed shapes
		Front,	// only the inside is drawn
		None	// both sides are drawn
	};

	struct Material
	{
		glm::vec3 ambient{ 0.f }; // base colour under ambient lighting 
		glm::vec3 diffuse{ 0.f }; // the amount of light reflected
		glm::vec3 specular{ 0.f }; // the strength of highlights
		float shininess{ 1.f }; // size and sharpness of highlights

		std::shared_ptr<Texture> diffuseMap;
		std::shared_ptr<Texture> specularMap;

		BlendMode blend{ BlendMode::Opaque };
		float opacity{ 1.f };		// multiplies the texture's alpha, used by Alpha and Additive
		float alphaCutoff{ 0.5f };	// used by Cutout
		CullMode cull{ CullMode::Auto };

		// drawn after everything solid, farthest first
		bool isTransparent() const { return blend == BlendMode::Alpha || blend == BlendMode::Additive; }

		// cull with auto worked out
		CullMode cullMode() const
		{
			if (cull != CullMode::Auto) return cull;
			return blend == BlendMode::Opaque ? CullMode::Back : CullMode::None;
		}

		// creates a material using a single colour
		static Material fromColour(const glm::vec3& colour, const glm::vec3& specular = glm::vec3(0.5f), float shininess = 32.f)
		{
			return { colour, colour, specular, shininess };
		}
		
		// tinted see-through material
		static Material glass(const glm::vec3& colour, float opacity = 0.4f)
		{
			Material m = fromColour(colour, glm::vec3(0.8f), 128.f);
			m.blend = BlendMode::Alpha;
			m.opacity = opacity;
			return m;
		}

		// a texture whose clear parts are holes
		static Material cutout(std::shared_ptr<Texture> diffuseMap)
		{
			Material m = fromMaps(std::move(diffuseMap));
			m.specular = glm::vec3(0.f);
			m.blend = BlendMode::Cutout;
			return m;
		}

		// creates a material using texture maps 
		static Material fromMaps(std::shared_ptr<Texture> diffuseMap, std::shared_ptr<Texture> specularMap = nullptr, float shininess = 32.f)
		{
			Material m;
			m.ambient = m.diffuse = glm::vec3(1.f); // the texture supplies the colour, so the tint is white
			m.specular = specularMap ? glm::vec3(1.f) : glm::vec3(0.5f);
			m.shininess = shininess;
			m.diffuseMap = std::move(diffuseMap);
			m.specularMap = std::move(specularMap);
			return m;
		}
	};
}