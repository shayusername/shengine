#include "tetris_ui.h"

TetrisUI::TetrisUI() : font(std::make_shared<sh::Font>("fonts/arial.ttf", 32)), hudText(font, "")
{
	hudText.anchor = sh::Anchor::Top;
}

void TetrisUI::render(sh::Renderer& renderer, const TetrisBoard& board)
{
    // Keep previews separate from the actual board and collision grid.
    updatePreview(nextPreviewBlocks, board.getNextPiece(), 6.2f, 3.7f, cachedNextShape, cachedNextColour);

    for (Block& block : nextPreviewBlocks) block.render(renderer);

    if (const TetrominoSpawn* held = board.getHeldPiece())
    {
        updatePreview(heldPreviewBlocks, *held, -6.2f, 3.7f, cachedHeldShape, cachedHeldColour);

        for (Block& block : heldPreviewBlocks) block.render(renderer);
    }
    else
    {
        heldPreviewBlocks.clear();
        cachedHeldShape = -1;
        cachedHeldColour = glm::vec3(-1.f);
    }

    std::string status;
    if (board.isGameOver()) status = "GAME OVER - press R to restart";
    else if (board.isPaused()) status = "PAUSED - press P to resume, or R to restart";
    else status = "";

    hudText.string = "Score: " + std::to_string(board.getScore()) + "   High score: " + std::to_string(board.getHighScore()) + "   Lines: " + std::to_string(board.getLines()) + "   Level: " + std::to_string(board.getLevel()) + "\n" + status;

    renderer.draw(hudText);
}

void TetrisUI::updatePreview(std::vector<Block>& previewBlocks, const TetrominoSpawn& piece, float centreX, float centreY, int& cachedShape, glm::vec3& cachedColour)
{
    const bool colourChanged = cachedColour.x != piece.colour.x || cachedColour.y != piece.colour.y || cachedColour.z != piece.colour.z;

    if (cachedShape != piece.shapeIndex || colourChanged || previewBlocks.size() != 4)
    {
        previewBlocks.clear();

        for (std::size_t i = 0; i < piece.offsets.size(); ++i)
        {
            previewBlocks.emplace_back(glm::vec3(0.f), piece.colour);
            previewBlocks.back().setScale(glm::vec3(tetris_grid::CELL_SIZE * 0.55f));
        }

        cachedShape = piece.shapeIndex;
        cachedColour = piece.colour;
    }

    int minX = piece.offsets[0].x;
    int maxX = piece.offsets[0].x;
    int minY = piece.offsets[0].y;
    int maxY = piece.offsets[0].y;

    for (const glm::ivec2& offset : piece.offsets)
    {
        minX = std::min(minX, offset.x);
        maxX = std::max(maxX, offset.x);
        minY = std::min(minY, offset.y);
        maxY = std::max(maxY, offset.y);
    }

    const float spacing = tetris_grid::CELL_SIZE * 0.72f;
    const float midX = (static_cast<float>(minX) + maxX) * 0.5f;
    const float midY = (static_cast<float>(minY) + maxY) * 0.5f;

    for (std::size_t i = 0; i < piece.offsets.size(); ++i)
    {
        const glm::ivec2& offset = piece.offsets[i];
        previewBlocks[i].setPosition(glm::vec3(
            centreX + (static_cast<float>(offset.x) - midX) * spacing,
            centreY + (static_cast<float>(offset.y) - midY) * spacing,
            0.f
        ));
    }
}