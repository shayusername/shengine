#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>
#include <stdexcept>

#include "primitives.h"
#include "../../external/stb/stb_image.h"
#include "game_object.h"

namespace sh
{
	struct PlaneSettings
	{
		float width = 10.f;
		float depth = 10.f;
		int cellsX = 10;
		int cellsZ = 10;
		float uvRepeat = 1.f;
	};

	// a flat plane facing up, used for the ground
	class Plane : public GameObject
	{
	public:
		explicit Plane(const PlaneSettings& settings = {}, Transform t = {}, Material m = {});

		// giving it height
		void generate(const std::function<float(float x, float z)>& height);
		void loadHeights(const std::string& imagePath, float heightScale = 10.f);
		void setHeights(std::vector<float> heights);
		void flatten();
		const std::vector<float>& heights() const { return m_heights; }

		// getters
		std::optional<float> heightAt(float worldX, float worldZ) const;
		std::optional<glm::vec3> normalAt(float worldX, float worldZ) const;
		bool sampleSurface(float worldX, float worldZ, SurfaceSample& out) const override;
		float width() const { return m_settings.width; }
		float depth() const { return m_settings.depth; }
		int cellsX() const { return m_settings.cellsX; }
		int cellsZ() const { return m_settings.cellsZ; }

	private:
		void rebuild();

		PlaneSettings m_settings;
		std::vector<float> m_heights;

		struct Cell { int x0, z0; float tx, tz; };
		std::optional<Cell> locate(float worldX, float worldZ) const;
	};
}