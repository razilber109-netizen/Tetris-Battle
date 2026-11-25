#include <iostream>
#include <cstdlib>   ֿ
#include <ctime>
#include "io_utils.h"
#include "GameManager.h"

int main() {

    hideCursor();
    srand(static_cast<unsigned int>(time(nullptr)));
    GameManager game;
    game.showMenu();

    return 0;
}