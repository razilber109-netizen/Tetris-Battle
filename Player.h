#ifndef TETRIS_BATTLE_PLAYER_H
    #define TETRIS_BATTLE_PLAYER_H 

    #include "Board.h"
    #include "Tetromino.h"
    #include "GameConfig.h"
    #include "PieceSequence.h"


    // Indices into a player's control-key array.
    enum KeyIndex {
        KEY_LEFT = 0,
        KEY_RIGHT,
        KEY_ROTATE_CW,
        KEY_ROTATE_CCW,
        KEY_DROP,
        KEY_HARD_DROP,
        NUM_KEYS = 6
    };

    // Manages one player's board, active/next pieces, score, controls, and garbage handling.
    class Player {
    public:
        Player(int boardX, int boardY, const char playerKeys[NUM_KEYS], PieceSequence& seq);

        // Resets score, board, and spawns the initial current and next pieces.
        void init();

        // Handles a keyboard input; returns true if the key belongs to this player.
        // If linesClearedOut is non-null, writes how many lines were cleared (e.g., on hard drop).
        bool handleKeyPress(char key, int* linesClearedOut = nullptr);

        // Advances gravity by one step; returns the number of cleared lines if the piece locked.
        int  updateStep();

        // Applies incoming garbage lines from the opponent and adjusts/checks the active piece.
        void receiveGarbageLines(int count);

        // Redraws the borders, board cells, score header, NEXT preview, and active piece.
        void drawFull();

        // Updates the score and cleared-line counters printed above the board.
        void updateScoreDisplay();

        void setColorMode(bool enabled) { colorMode = enabled; }
        bool isGameOver() { return gameOver; }
        int  getScore() { return score; }
        int  getLinesCleared() { return linesClearedCount; }

    private:
        int boardLeftX;           // Console X coordinate of column 0 of this player's board.
        int boardTopY;            // Console Y coordinate of row 0 of this player's board.
        int score;
        int linesClearedCount;
        bool gameOver;
        bool colorMode;
        char keys[NUM_KEYS];      // Lowercase key bindings for this player.
        PieceSequence& sequence;  // Reference to the shared piece sequence.
        size_t currentPieceIndex; // Current position inside the shared sequence.
        Board board;
        Tetromino currentPiece;
        Tetromino nextPiece;

        // Promotes nextPiece into currentPiece and fetches a new preview piece.
        void spawnNewPiece();

        // Locks currentPiece onto the board, clears full lines, updates score, and spawns the next piece.
        int  lockAndProcessLines();

        // Moves currentPiece by (dx, dy) if the destination is valid.
        void tryMove(int dx, int dy);

        // Rotates currentPiece if the rotated position does not collide.
        void tryRotate(bool clockwise);

        // Instantly drops currentPiece to the lowest valid row and locks it.
        int  executeHardDrop();
    };
#endif // TETRIS_BATTLE_PLAYER_H