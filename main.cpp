#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include "GameManager.h"
#include "RunConfig.h"

int main(int argc, char* argv[]) {
    RunConfig config;
    std::string errorMessage;
    if (!parseCommandLineArgs(argc, argv, config, errorMessage)) {
        std::cerr << "Error: " << errorMessage << "\n"
            << "Usage: " << (argc > 0 ? argv[0] : "Tetris-Battle")
            << " [-path <folder>] [-load [-silent] | -save]\n";
        return 1;
    }

    // Seed the random number generator once for the whole run.
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // Create and start the main Tetris Battle game controller.
    GameManager game(config);
    return game.run();
}