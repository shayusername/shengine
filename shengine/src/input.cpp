#include "../include/engine/input.h"

namespace
{
	// keys and buttons come in as enums; out-of-range values (like Key::Unknown) simply report false
	bool inRange(int index, int count) { return index >= 0 && index < count; }
}

namespace sh
{
	Input::Input(Window& window)
		: m_window(window)
	{
		m_window.m_input = this;

		// read the real state once and treat it as already seen,
		// so a key held while the program starts doesn't count as a click
		update();
		m_prevKeys = m_keys;
		m_prevButtons = m_buttons;
	}

	Input::~Input()
	{
		m_window.m_input = nullptr;
	}

	void Input::update()
	{
		// last frame's "now" becomes this frame's "before"
		m_prevKeys = m_keys;
		m_prevButtons = m_buttons;

		// valid GLFW key codes run from GLFW_KEY_SPACE (32) up to GLFW_KEY_LAST
		for (int k = GLFW_KEY_SPACE; k <= GLFW_KEY_LAST; ++k)
			m_keys[k] = m_window.isKeyDown(k);

		for (int b = 0; b < kButtonCount; ++b)
			m_buttons[b] = m_window.isMouseButtonDown(b);

		m_mousePosition = m_window.mousePosition();
		m_mouseDelta = m_window.mouseDelta();
		m_scrollDelta = m_window.scrollDelta();
	}

	// ---- keyboard ----
	bool Input::isKeyPressed(Key key) const
	{
		const int k = static_cast<int>(key);
		return inRange(k, kKeyCount) && m_keys[k];
	}

	bool Input::isKeyClicked(Key key) const
	{
		const int k = static_cast<int>(key);
		return inRange(k, kKeyCount) && m_keys[k] && !m_prevKeys[k];
	}

	bool Input::isKeyReleased(Key key) const
	{
		const int k = static_cast<int>(key);
		return inRange(k, kKeyCount) && !m_keys[k] && m_prevKeys[k];
	}

	// ---- mouse buttons ----
	bool Input::isMousePressed(MouseButton button) const
	{
		const int b = static_cast<int>(button);
		return inRange(b, kButtonCount) && m_buttons[b];
	}

	bool Input::isMouseClicked(MouseButton button) const
	{
		const int b = static_cast<int>(button);
		return inRange(b, kButtonCount) && m_buttons[b] && !m_prevButtons[b];
	}

	bool Input::isMouseReleased(MouseButton button) const
	{
		const int b = static_cast<int>(button);
		return inRange(b, kButtonCount) && !m_buttons[b] && m_prevButtons[b];
	}

	// ---- built-in movement ----
	glm::vec3 Input::moveAxis() const
	{
		glm::vec3 axis(0.f);
		if (isKeyPressed(Key::D)) axis.x += 1.f;
		if (isKeyPressed(Key::A)) axis.x -= 1.f;
		if (isKeyPressed(Key::W)) axis.y += 1.f;
		if (isKeyPressed(Key::S)) axis.y -= 1.f;
		if (isKeyPressed(Key::Space)) axis.z += 1.f;
		if (isKeyPressed(Key::LeftShift)) axis.z -= 1.f;

		// normalise
		if (glm::length(axis) > 1.f) axis = glm::normalize(axis);
		return axis;
	}
}