#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <unordered_map>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <glm/gtc/type_ptr.hpp>

#include "mesh.h"

namespace sh
{
	struct ModelOptions
	{
		bool flipUVs = true;
	};

	class Model
	{
	public:
		// loads anything that assimp can read
		explicit Model(const std::string& path, const ModelOptions& options = {});

		Model(const Model&) = delete;
		Model& operator=(const Model&) = delete;
		Model(Model&&) noexcept = default;
		Model& operator=(Model&&) noexcept = default;

		const std::vector<Mesh>& meshes() const { return m_meshes; }
		std::vector<Mesh>& meshes() { return m_meshes; }
		const std::string& path() const { return m_path; }

	private:
		std::string m_path;
		std::vector<Mesh> m_meshes;
	};
}