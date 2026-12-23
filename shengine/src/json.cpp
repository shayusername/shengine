#include "shengine/json.h"

namespace sh
{
	Json loadJson(const std::string& path)
	{
		std::ifstream file(path);
		if (!file) throw std::runtime_error("failed to open JSON file '" + path + "'");

		try
		{
			return Json::parse(file, nullptr, true, true);
		}
		catch (const Json::parse_error& error)
		{
			throw std::runtime_error("invalid JSON in '" + path + "': " + error.what());
		}
	}
}