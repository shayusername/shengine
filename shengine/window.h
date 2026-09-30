#pragma once
#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

namespace sh
{
	class Window
	{
	public:
		Window(int width, int height, const std::string& title);
		~Window();

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;

		bool isOpen() const;
		void close();

		void beginFrame();	// polls events, updates delta time and per-frame input
		void endFrame();	// swaps buffers

		float deltaTime() const { return m_deltaTime; }
		int width() const { return m_width; }
		int height() const { return m_height; }
		float aspectRatio() const;

		bool isKeyDown(int glfwKey) const;
		glm::vec2 mouseDelta() const { return m_mouseDelta; }	// this frame; +y is up
		float scrollDelta() const { return m_scrollDelta; }		// this frame
		void setCursorCaptured(bool captured);

	private:
		void onResize(int width, int height);
		void onMouseMove(double x, double y);
		void onScroll(double yOffset);

		GLFWwindow* m_window = nullptr;
		int m_width;
		int m_height;

		float m_deltaTime = 0.f;
		double m_lastFrameTime = 0.0;

		glm::vec2 m_mouseDelta{ 0.f };
		float m_scrollDelta = 0.f;
		glm::dvec2 m_lastMouse{ 0.0 };
		bool m_firstMouse = true;
	};
}