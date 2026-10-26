#include "tetris_input_handler.h"

void TetrisInputHandler::handleInput(sh::Input& input, sh::Window& window, TetrisBoard& board, float deltaTime)
{
    if (input.isKeyPressed(sh::Key::Escape)) window.close();

    deltaTime = std::max(deltaTime, 0.f);

    const bool resetDown = input.isKeyPressed(sh::Key::R);
    const bool pauseDown = input.isKeyPressed(sh::Key::P);

    const bool leftDown = input.isKeyPressed(sh::Key::A);
    const bool rightDown = input.isKeyPressed(sh::Key::D);
    const bool rotateCWDown = input.isKeyPressed(sh::Key::W);
    const bool rotateCCWDown = input.isKeyPressed(sh::Key::LeftShift);
    const bool softDropDown = input.isKeyPressed(sh::Key::S);
    const bool hardDropDown = input.isKeyPressed(sh::Key::Space);
    const bool holdDown = input.isKeyPressed(sh::Key::C);

    // restart takes priority over other actions
    if (resetDown && !resetWasDown)
    {
        board.reset();
        resetWasDown = resetDown;
        pauseWasDown = pauseDown;
        synchroniseGameplayKeys(leftDown, rightDown, rotateCWDown, rotateCCWDown, holdDown, hardDropDown);
        board.setSoftDrop(false);
        return;
    }
    resetWasDown = resetDown;

    // pause/resume only triggers once per press
    if (pauseDown && !pauseWasDown)
    {
        board.togglePause();
        pauseWasDown = pauseDown;
        synchroniseGameplayKeys(leftDown, rightDown, rotateCWDown, rotateCCWDown, holdDown, hardDropDown);
        board.setSoftDrop(false);
        return;
    }
    pauseWasDown = pauseDown;

    // keep the input state synchronised while paused or game over
    if (board.isPaused() || board.isGameOver())
    {
        synchroniseGameplayKeys(leftDown, rightDown, rotateCWDown, rotateCCWDown, holdDown, hardDropDown);
        board.setSoftDrop(false);
        return;
    }

    // opposing horizontal inputs cancel each other
    if (leftDown && rightDown)
    {
        leftWasDown = true;
        rightWasDown = true;
        leftHeldTime = rightHeldTime = 0.f;
        leftRepeatTimer = rightRepeatTimer = 0.f;
    }
    else
    {
        processHorizontalKey(leftDown, leftWasDown, leftHeldTime, leftRepeatTimer, -1, deltaTime, board);
        processHorizontalKey(rightDown, rightWasDown, rightHeldTime, rightRepeatTimer, 1, deltaTime, board);
    }

    if (holdDown && !holdWasDown) board.holdActivePiece();

    // rotation is triggered only on the initial key press
    if (rotateCWDown && !rotateCWWasDown) board.rotateActive(true);
    if (rotateCCWDown && !rotateCCWWasDown) board.rotateActive(false);
    if (hardDropDown && !hardDropWasDown) board.hardDrop();

    // soft drop stays enabled for as long as down is held
    board.setSoftDrop(softDropDown);

    rotateCWWasDown = rotateCWDown;
    rotateCCWWasDown = rotateCCWDown;
    hardDropWasDown = hardDropDown;
    holdWasDown = holdDown;
}

void TetrisInputHandler::processHorizontalKey(bool isDown, bool& wasDown, float& heldTime, float& repeatTimer, int direction, float deltaTime, TetrisBoard& board)
{
    if (!isDown)
    {
        wasDown = false;
        heldTime = 0.f;
        repeatTimer = 0.f;
        return;
    }

    if (!wasDown)
    {
        // move immediately when first pressed
        board.moveHorizontal(direction);
        heldTime = 0.f;
        repeatTimer = 0.f;
        wasDown = true;
        return;
    }

    const float previousHeldTime = heldTime;
    heldTime += deltaTime;

    if (heldTime >= HORIZONTAL_REPEAT_DELAY)
    {
        // count only the time beyond the initial repeat delay
        if (previousHeldTime < HORIZONTAL_REPEAT_DELAY) repeatTimer += heldTime - HORIZONTAL_REPEAT_DELAY;
        else repeatTimer += deltaTime;

        while (repeatTimer >= HORIZONTAL_REPEAT_INTERVAL)
        {
            board.moveHorizontal(direction);
            repeatTimer -= HORIZONTAL_REPEAT_INTERVAL;
        }
    }
}

void TetrisInputHandler::synchroniseGameplayKeys(bool leftDown, bool rightDown, bool rotateCWDown, bool rotateCCWDown, bool holdDown, bool hardDropDown)
{
    leftWasDown = leftDown;
    rightWasDown = rightDown;
    rotateCWWasDown = rotateCWDown;
    rotateCCWWasDown = rotateCCWDown;
    holdWasDown = holdDown;
    hardDropWasDown = hardDropDown;

    leftHeldTime = 0.f;
    rightHeldTime = 0.f;
    leftRepeatTimer = 0.f;
    rightRepeatTimer = 0.f;
}
