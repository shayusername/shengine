#include "tetris_ui.h"

TetrisUI::TetrisUI() : font(std::make_shared<sh::Font>("fonts/arial.ttf", 48)), scoreText(font, "Score: 0")
{
	scoreText.anchor = sh::Anchor::Top;
}

void TetrisUI::render(sh::Renderer& renderer, int score)
{
	scoreText.string = "Score: " + std::to_string(score);

	renderer.draw(scoreText);
}