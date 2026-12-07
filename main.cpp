#include <cstdlib>
#include <ctime>
#include "io_utils.h"
#include "GameManager.h"

int main() {
    // Prepare the console cursor and seed the random number generator.
    hideCursor();
    srand((unsigned int)(time(nullptr)));

    // Create and start the main Tetris Battle game controller.
    GameManager game;
    game.run();

    return 0;
}