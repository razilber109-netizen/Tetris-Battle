#ifndef TETRIS_BATTLE_BOARD_H
    #define TETRIS_BATTLE_BOARD_H

    #include "GameConfig.h"
    #include "Tetromino.h" 


    class Board {
    private:

        int grid[GameConfig::BOARD_HEIGHT][GameConfig::BOARD_WIDTH] = {};

    public:
        Board() { clear(); }
        void clear();
        bool isValidPosition(const Tetromino& piece, int offsetX = 0, int offsetY = 0) const;
        void lockPiece(const Tetromino& piece);
        int clearFullLines();
        bool addGarbageLines(int count); // Returns false if player tops out

        int getCell(int row, int col) const {
            if (row < 0 || row >= GameConfig::BOARD_HEIGHT || col < 0 || col >= GameConfig::BOARD_WIDTH) {
                return -1; // Invalid position
            }
            return grid[row][col];
        }
        void drawBorders(int leftX, int topY) const;
        void draw(int leftX, int topY) const;
    };

#endif //TETRIS_BATTLE_BOARD_H