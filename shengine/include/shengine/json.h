#pragma once
#include <stdexcept>
#include <string>
#include <fstream>
#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

namespace sh
{
	using Json = nlohmann::json;

	// reads and parses a JSON file
	Json loadJson(const std::string& path);
}

// lets JSON arrays be read straight in glm vectors
namespace glm
{
	template <length_t L, typename T, qualifier Q>
	void from_json(const nlohmann::json& json, vec<L, T, Q>& value)
	{
		if (!json.is_array() || json.size() != static_cast<std::size_t>(L))
		{
			throw std::runtime_error("expected an array of " + std::to_string(L) + " numbers, got " + json.dump());
		}
		for (length_t i = 0; i < L; ++i) value[i] = json[static_cast<std::size_t>(i)].template get<T>();
	}

	template <length_t L, typename T, qualifier Q>
	void to_json(nlohmann::json& json, const vec<L, T, Q>& value)
	{
		json = nlohmann::json::array();
		for (length_t i = 0; i < L; ++i) json.push_back(value[i]);
	}
}