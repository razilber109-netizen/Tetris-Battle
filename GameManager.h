#ifndef TETRIS_BATTLE_GAMEMANAGER_H
    #define TETRIS_BATTLE_GAMEMANAGER_H

    #include "Player.h"
    #include "GameConfig.h"

    // Controls the main menu, match lifecycle, two-player game loop, and garbage exchange.
    class GameManager {
    public:
        GameManager();

        // Runs the top-level menu loop until the user exits.
        void run();

    private:
        PieceSequence pieceSequence; // Shared piece order for both players.

        Player player1;
        Player player2;

        bool isGamePaused; // True when a match is paused via ESC and can be resumed.
        bool isColorMode;  // True when colored Tetromino rendering is enabled.

        // Menu and UI screens.
        void showMenu();
        void showInstructions();
        void showGameOverBanner(int winner);

        // Match lifecycle helpers.
        void startNewGame();
        void resumeGame();
        void gameLoop();

        // Checks if either player lost, announces the winner, and returns true if the match ended.
        bool handleGameOverIfNeeded();

        // Converts the number of lines cleared in a single move into garbage lines for the opponent.
        int  calculateGarbage(int linesCleared);
    };


#endif //TETRIS_BATTLE_GAMEMANAGER_H