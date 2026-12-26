#pragma once
#include <memory>
#include <filesystem>
#include "text.h"

namespace sh
{
	// an on screen frame rate counter
	class FPS : public UIText
	{
	public:
		FPS(); // uses a font that comes with the operating system
		explicit FPS(std::shared_ptr<Font> f);

		void render(); 

		float value() const { return m_fps; } // fps averaged over the last interval
		float frameTime() const { return m_fps > 0.f ? 1000.f / m_fps : 0.f; } // milliseconds

		float updateInterval = 0.5f; // seconds between changes of fps
		bool showFrameTime = true;

	private:
		void count();

		double m_intervalStart = -1.0; // negative until first frame
		int m_frames = 0;
		float m_fps = 0.f;
	};
}