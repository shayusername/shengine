#include "shengine/fps.h"
#include "shengine/renderer.h"


namespace
{
	constexpr unsigned int kFontSize = 24;

	// loaded once and shared by every counter that wasn't given a font
	std::shared_ptr<sh::Font> defaultFont()
	{
		static std::weak_ptr<sh::Font> cache;
		if (auto font = cache.lock()) return font;

		const char* candidates[] = {
			"C:/Windows/Fonts/arial.ttf",
			"/System/Library/Fonts/Supplemental/Arial.ttf",
			"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
			"/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
			"/usr/share/fonts/TTF/DejaVuSans.ttf",
			"assets/fonts/font.ttf"
		};

		for (const char* path : candidates)
		{
			if (!std::filesystem::exists(path)) continue;
			auto font = std::make_shared<sh::Font>(path, kFontSize);
			cache = font;
			return font;
		}

		throw std::runtime_error("found no font, put one at assets/fonts/font.ttf or pass a font in");
	}
}

namespace sh
{
	FPS::FPS() : FPS(defaultFont()) {}

	FPS::FPS(std::shared_ptr<Font> f) : UIText(std::move(f), "FPS: --")
	{
		// a little way in from the top left corner
		offset = glm::vec3(10.f);
	}

	void FPS::render()
	{
		count();
		if (Renderer* renderer = Renderer::current()) renderer->draw(*this);
	}

	void FPS::count()
	{
		const double now = glfwGetTime();
		if (m_intervalStart < 0.0)
		{
			m_intervalStart = now;
			return;
		}

		m_frames++;
		const double elapsed = now - m_intervalStart;
		if (elapsed < updateInterval || elapsed <= 0.0) return;

		m_fps = static_cast<float>(m_frames / elapsed);
		m_frames = 0;
		m_intervalStart = now;

		char buffer[64];
		if (showFrameTime) std::snprintf(buffer, sizeof(buffer), "FPS: %.0f (%.2f ms)", m_fps, frameTime());
		else std::snprintf(buffer, sizeof(buffer), "FPS: %.0f", m_fps);
		string = buffer;
	}
}