#pragma once
#include <memory>
#include <string>
#include <glm/glm.hpp>

#include "font.h"
#include "text_mesh.h"
#include "transform.h"

namespace sh
{
	// a point on the text's bounding box, used as the pivot of text
	enum class Anchor
	{
		TopLeft, Top, TopRight,
		Left, Center, Right,
		BottomLeft, Bottom, BottomRight
	};

	// (0,0) = bottom-left ... (1,1) = top-right
	glm::vec2 anchorFraction(Anchor anchor);

	// game object text that exists in the world
	class Text
	{
	public:
		Text(std::shared_ptr<Font> f, std::string s = "") : font(std::move(f)), string(std::move(s)) {}

		std::shared_ptr<Font> font;
		std::string string;
		Transform transform;
		glm::vec4 colour{ 1.f };
		Anchor anchor{ Anchor::Center }; // the part of the text that sits at transform.position
		bool billboard{ false }; // turn to face the camera
		bool visible{ true };

		const TextMesh& mesh() const; // brings the cached quads up to date, then returns them

	private:
		mutable TextMesh m_mesh;
	};

	// user interface text that is always on screen
	class UIText
	{
	public:
		UIText(std::shared_ptr<Font> f, std::string s = "") : font(std::move(f)), string(std::move(s)) {}

		std::shared_ptr<Font> font;
		std::string string;
		Anchor anchor{ Anchor::TopLeft }; // which screen edge or corner it hangs from
		glm::vec2 offset{ 0.f }; // pixels away from that point
		float scale{ 1.f };
		glm::vec4 colour{ 1.f };
		bool visible{ true };

		const TextMesh& mesh() const;

	private:
		mutable TextMesh m_mesh;
	};
}