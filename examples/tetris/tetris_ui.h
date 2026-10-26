#pragma once
#include "tetris_board.h"

class TetrisUI
{
public:
	TetrisUI();

	void render(sh::Renderer& renderer, const TetrisBoard& board);

private:
	void updatePreview(std::vector<Block>& previewBlocks, const TetrominoSpawn& piece, float centreX, float centreY, int& cachedShape, glm::vec3& cachedColour);

	std::shared_ptr<sh::Font> font;
	sh::UIText hudText;

	std::vector<Block> nextPreviewBlocks;
	std::vector<Block> heldPreviewBlocks;

	int cachedNextShape = -1;
	int cachedHeldShape = -1;
	glm::vec3 cachedNextColour = glm::vec3(-1.f);
	glm::vec3 cachedHeldColour = glm::vec3(-1.f);
};