#pragma once
#include <array>

namespace sh
{
	enum class PostEffect
	{
		None,
		Invert,
		Greyscale,
		Sharpen,
		Blur,
		EdgeDetect,
		Custom // uses your own kernel
	};

	// how a picture is changed on its way to the screen
	struct PostProcess
	{
		PostEffect effect{ PostEffect::None };
		float strength{ 1.f }; // 0 is the original picture, 1 is the full effect
		float radius{ 2.f }; // pixels between the samples of a kernel

		// the weights of a pixel and its eight neighbours, top row first
		std::array<float, 9> kernel{ 0.f, 0.f, 0.f,  0.f, 1.f, 0.f,  0.f, 0.f, 0.f };
	};
}