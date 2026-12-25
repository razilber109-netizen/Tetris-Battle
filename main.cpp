#include <cstdlib>
#include <ctime>
#include "GameManager.h"

int main() {
    // Seed the random number generator once for the whole run.
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // Create and start the main Tetris Battle game controller.
    GameManager game;
    game.run();

    return 0;
}