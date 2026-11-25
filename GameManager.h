#ifndef TETRIS_BATTLE_GAMEMANAGER_H
    #define TETRIS_BATTLE_GAMEMANAGER_H

    #include "Player.h"
    #include "GameConfig.h"

    class GameManager {
    public:
        GameManager();
        void run();

    private:
        PieceSequence pieceSequence;

        Player player1;
        Player player2;

        bool isGamePaused;   
        bool isColorMode;   

        void showMenu() const;
        void showInstructions() const;
        void showGameOverBanner(int winner) const; 

        void startNewGame();
        void resumeGame();
        void gameLoop();

        int  calculateGarbage(int linesCleared) const;
        void clearScreen() const;
    };


#endif //TETRIS_BATTLE_GAMEMANAGER_H
