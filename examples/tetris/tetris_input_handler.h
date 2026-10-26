#pragma once

#include "../shengine.h"
#include "tetris_board.h"

#include <algorithm>

class TetrisInputHandler
{
public:
    void handleInput(sh::Input& input, sh::Window& window, TetrisBoard& board, float deltaTime);

private:
    void processHorizontalKey(bool isDown, bool& wasDown, float& heldTime, float& repeatTimer, int direction, float deltaTime, TetrisBoard& board);

    void synchroniseGameplayKeys(bool leftDown, bool rightDown, bool rotateCWDown, bool rotateCCWDown, bool holdDown, bool hardDropDown);

    static constexpr float HORIZONTAL_REPEAT_DELAY = 0.16f;
    static constexpr float HORIZONTAL_REPEAT_INTERVAL = 0.05f;

    bool leftWasDown = false;
    bool rightWasDown = false;
    bool rotateCWWasDown = false;
    bool rotateCCWWasDown = false;
    bool hardDropWasDown = false;
    bool holdWasDown = false;
    bool pauseWasDown = false;
    bool resetWasDown = false;

    float leftHeldTime = 0.f;
    float rightHeldTime = 0.f;
    float leftRepeatTimer = 0.f;
    float rightRepeatTimer = 0.f;
};