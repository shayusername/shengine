#include "shengine/window.h"
#include "shengine/input.h"

namespace sh
{
	Window::Window(int width, int height, const std::string& title) : m_width(width), m_height(height)
	{
		if (!glfwInit())
			throw std::runtime_error("failed to initialise GLFW");

		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
		glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
		// 24 bits of depth and 8 of stencil, packed together in one buffer
		glfwWindowHint(GLFW_DEPTH_BITS, 24);
		glfwWindowHint(GLFW_STENCIL_BITS, 8);
		m_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
		if (!m_window)
		{
			glfwTerminate();
			throw std::runtime_error("failed to create window");
		}
		glfwMakeContextCurrent(m_window);

		// remember presses that start and end between two polls
		glfwSetInputMode(m_window, GLFW_STICKY_KEYS, GLFW_TRUE);
		glfwSetInputMode(m_window, GLFW_STICKY_MOUSE_BUTTONS, GLFW_TRUE);

		// the destructor doesn't run if a constructor throws, so clean up by hand
		if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
		{
			glfwDestroyWindow(m_window);
			glfwTerminate();
			throw std::runtime_error("failed to initialise GLAD");
		}

		// vsync
		glfwSwapInterval(m_vsync ? 1 : 0);

		// on high-DPI screens the framebuffer can be bigger than the window
		glfwGetFramebufferSize(m_window, &m_width, &m_height);
		glViewport(0, 0, m_width, m_height);

		// route GLFW's C callbacks back into this object
		glfwSetWindowUserPointer(m_window, this);
		glfwSetFramebufferSizeCallback(m_window, [](GLFWwindow* w, int width, int height) {
			static_cast<Window*>(glfwGetWindowUserPointer(w))->onResize(width, height);
			});
		glfwSetCursorPosCallback(m_window, [](GLFWwindow* w, double x, double y) {
			static_cast<Window*>(glfwGetWindowUserPointer(w))->onMouseMove(x, y);
			});
		glfwSetScrollCallback(m_window, [](GLFWwindow* w, double, double yOffset) {
			static_cast<Window*>(glfwGetWindowUserPointer(w))->onScroll(yOffset);
			});

		m_lastFrameTime = glfwGetTime();
	}

	Window::~Window()
	{
		glfwDestroyWindow(m_window);
		glfwTerminate();
	}

	bool Window::isOpen() const { return !glfwWindowShouldClose(m_window); }
	void Window::close() { glfwSetWindowShouldClose(m_window, true); }

	void Window::beginFrame()
	{
		m_mouseDelta = glm::vec2(0.f);
		m_scrollDelta = 0.f;
		glfwPollEvents(); // callbacks fire here and fill the deltas above

		double now = glfwGetTime();
		m_rawDeltaTime = static_cast<float>(now - m_lastFrameTime);
		m_deltaTime = std::min(m_rawDeltaTime, m_maxDeltaTime);
		m_lastFrameTime = now;

		if (m_input) m_input->update();
	}

	void Window::endFrame() { glfwSwapBuffers(m_window); }

	float Window::aspectRatio() const
	{
		return m_height > 0 ? static_cast<float>(m_width) / static_cast<float>(m_height) : 1.f;	// 0 when minimised
	}

	bool Window::isKeyDown(int key) const { return glfwGetKey(m_window, key) == GLFW_PRESS; }

	bool Window::isMouseButtonDown(int button) const { return glfwGetMouseButton(m_window, button) == GLFW_PRESS; }

	void Window::setCursorCaptured(bool captured)
	{
		glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
		m_firstMouse = true; // avoids a jump when capture toggles
	}

	void Window::setVSync(bool enabled)
	{
		m_vsync = enabled;
		glfwSwapInterval(enabled ? 1 : 0);
	}

	void Window::onResize(int width, int height)
	{
		m_width = width;
		m_height = height;
		glViewport(0, 0, width, height);
	}

	void Window::onMouseMove(double x, double y)
	{
		if (m_firstMouse)
		{
			m_lastMouse = { x, y };
			m_firstMouse = false;
		}
		m_mouseDelta += glm::vec2(static_cast<float>(x - m_lastMouse.x),
			static_cast<float>(m_lastMouse.y - y));
		m_lastMouse = { x, y };
	}

	void Window::onScroll(double yOffset)
	{
		m_scrollDelta += static_cast<float>(yOffset);
	}
}