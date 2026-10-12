#include "game.h"

int main()
{
	Game game;

    while (game.getWindow().isOpen())
    {
        // begin frame
        game.getWindow().beginFrame();
        
        // update everything and draw the frame
        game.handleInput();
        game.update();
        game.render();

        // end the frame
        game.getWindow().endFrame();
    }
}