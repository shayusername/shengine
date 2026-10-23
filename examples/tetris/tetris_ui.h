#pragma once
#include "../shengine.h"

#include <memory>

class TetrisUI
{
public:
	TetrisUI();

	void render(sh::Renderer& renderer, int score);

private:
	std::shared_ptr<sh::Font> font;
	sh::UIText scoreText;
};