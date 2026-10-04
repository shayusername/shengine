#include "../include/engine/text.h"

namespace sh
{
	glm::vec2 anchorFraction(Anchor anchor)
	{
		switch (anchor)
		{
		case Anchor::TopLeft: return { 0.0f, 1.0f };
		case Anchor::Top: return { 0.5f, 1.0f };
		case Anchor::TopRight: return { 1.0f, 1.0f };
		case Anchor::Left: return { 0.0f, 0.5f };
		case Anchor::Center: return { 0.5f, 0.5f };
		case Anchor::Right: return { 1.0f, 0.5f };
		case Anchor::BottomLeft: return { 0.0f, 0.0f };
		case Anchor::Bottom: return { 0.5f, 0.0f };
		case Anchor::BottomRight: return { 1.0f, 0.0f };
		}
		return { 0.f, 0.f };
	}

	const TextMesh& Text::mesh() const
	{
		m_mesh.update(*font, string);
		return m_mesh;
	}

	const TextMesh& UIText::mesh() const
	{
		m_mesh.update(*font, string);
		return m_mesh;
	}
}