#pragma once
#include <cstddef>

namespace sh::embedded
{
	// one GLSL file baked into the engine by the build
	struct ShaderFile
	{
		const char* name;
		const unsigned char* data;
		std::size_t size;
	};

	// defined in the generated file
	extern const ShaderFile kShaderFiles[];
	extern const std::size_t kShaderFileCount;
}