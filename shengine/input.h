#pragma once
#include <array>
#include <glm/glm.hpp>

#include "keys.h"
#include "window.h"

namespace sh
{
	class Input
	{
	public:
		explicit Input(Window& window);
		~Input();

		Input(const Input&) = delete;
		Input& operator=(const Input&) = delete;

		// keyboard
		bool isKeyPressed(Key key) const;		// held down: true every frame while the key is down
		bool isKeyClicked(Key key) const;		// went down THIS frame: true for exactly one frame
		bool isKeyReleased(Key key) const;		// came up THIS frame: true for exactly one frame

		// mouse buttons (same three states)
		bool isMousePressed(MouseButton button) const;
		bool isMouseClicked(MouseButton button) const;
		bool isMouseReleased(MouseButton button) const;

		// mouse movement
		glm::vec2 mousePosition() const { return m_mousePosition; }		// window coordinates, origin top-left
		glm::vec2 mouseDelta() const { return m_mouseDelta; }			// movement this frame; +y is up
		float scrollDelta() const { return m_scrollDelta; }				// wheel movement this frame

		// built-in movement
		glm::vec2 moveAxis() const;

	private:
		friend class Window;
		void update();

		static constexpr int kKeyCount = GLFW_KEY_LAST + 1;
		static constexpr int kButtonCount = GLFW_MOUSE_BUTTON_LAST + 1;

		Window& m_window;

		std::array<bool, kKeyCount> m_keys{};
		std::array<bool, kKeyCount> m_prevKeys{};
		std::array<bool, kButtonCount> m_buttons{};
		std::array<bool, kButtonCount> m_prevButtons{};

		glm::vec2 m_mousePosition{ 0.f };
		glm::vec2 m_mouseDelta{ 0.f };
		float m_scrollDelta = 0.f;
	};
}