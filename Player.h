#ifndef TETRIS_BATTLE_PLAYER_H
    #define TETRIS_BATTLE_PLAYER_H 

    #include "Board.h"
    #include "Tetromino.h"
    #include "GameConfig.h"
    #include "PieceSequence.h"


    class Player {
    public:
        enum KeyIndex {
            KEY_LEFT = 0,
            KEY_RIGHT,
            KEY_ROTATE_CW,   
            KEY_ROTATE_CCW,  
            KEY_DROP,        
            KEY_HARD_DROP,   
            NUM_KEYS = 6
        };

        Player(int boardX, int boardY, const char playerKeys[NUM_KEYS], PieceSequence& seq);
        void init();
        bool handleKeyPress(char key);
        int  updateStep(); 
        void receiveGarbageLines(int count);
        void drawFull() const;          
        void updateScoreDisplay() const;
        void setColorMode(bool enabled) { colorMode = enabled; }
        bool isGameOver() const { return gameOver; }
        int  getScore() const { return score; }
        int  getLinesCleared() const { return linesClearedCount; }

    private:
        int boardLeftX;
        int boardTopY;
        int score;
        int linesClearedCount;
        bool gameOver;
        bool colorMode;
        char keys[NUM_KEYS];
        PieceSequence& sequence;
        size_t currentPieceIndex;
        Board board;
        Tetromino currentPiece;
        Tetromino nextPiece;

        void spawnNewPiece();
        int  lockAndProcessLines();
        void tryMove(int dx, int dy);
        void tryRotate(bool clockwise);
        int  executeHardDrop();

    };
#endif // TETRIS_BATTLE_PLAYER_H