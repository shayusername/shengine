#pragma once
#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <stdexcept>
#include <algorithm>

namespace sh
{
	class Input;

	class Window
	{
	public:
		Window(int width, int height, const std::string& title);
		~Window();

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;

		bool isOpen() const;
		void close();

		void beginFrame();
		void endFrame();

		float deltaTime() const { return m_deltaTime; }
		float rawDeltaTime() const { return m_rawDeltaTime; }
		float maxDeltaTime() const { return m_maxDeltaTime; }
		void setMaxDeltaTime(float seconds) { m_maxDeltaTime = std::max(seconds, 0.001f); }
		int width() const { return m_width; }
		int height() const { return m_height; }
		float aspectRatio() const;

		void setCursorCaptured(bool captured);

		// wait for the screen before showing each frame,on by default
		void setVSync(bool enabled);
		bool vsync() const { return m_vsync; }

	private:
		friend class Input;

		// raw input access
		bool isKeyDown(int glfwKey) const;
		bool isMouseButtonDown(int glfwButton) const;
		glm::vec2 mousePosition() const { return glm::vec2(m_lastMouse); }
		glm::vec2 mouseDelta() const { return m_mouseDelta; }
		float scrollDelta() const { return m_scrollDelta; }

		void onResize(int width, int height);
		void onMouseMove(double x, double y);
		void onScroll(double yOffset);

		GLFWwindow* m_window = nullptr;
		int m_width;
		int m_height;

		float m_deltaTime = 0.f;
		float m_rawDeltaTime = 0.f;
		float m_maxDeltaTime = 0.1f;
		double m_lastFrameTime = 0.0;

		glm::vec2 m_mouseDelta{ 0.f };
		float m_scrollDelta = 0.f;
		glm::dvec2 m_lastMouse{ 0.0 };
		bool m_firstMouse = true;

		bool m_vsync = true;

		Input* m_input = nullptr;
	};
}