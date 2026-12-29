#pragma once
#include "GameConfig.h"
#include "Tetromino.h" 


// Manages a single player's 20x10 Tetris grid, collision checks, line clears, and garbage rows.
class Board {
private:
    // Cell values: 0 = empty, 1..7 = TetrominoType, 8 = garbage block.
    int grid[BOARD_HEIGHT][BOARD_WIDTH] = {};

public:
    Board() { clear(); }

    // Resets every cell on the board to EMPTY_CELL.
    void clear();

    // Returns true if piece shifted by (offsetX, offsetY) stays in bounds and does not overlap locked blocks.
    bool isValidPosition(const Tetromino& piece, int offsetX = 0, int offsetY = 0) const;

    // Copies the piece's 4 blocks permanently into the grid.
    void lockPiece(const Tetromino& piece);

    // Removes all completely filled rows, shifts rows above downward, and returns the count cleared.
    int clearFullLines();

    // Clears a single cell (used by DrillPiece as it burrows downward).
    void clearCell(int row, int col);

    // Clears an entire row and shifts rows above it downward (used by LaserPiece).
    void clearRow(int row);

    // Pushes existing rows up by count using explicit gap columns; returns false on top overflow.
    bool addGarbageLines(int count, int hole1, int hole2);

    // Pushes existing rows up by count and inserts garbage rows at the bottom; returns false on top overflow.
    bool addGarbageLines(int count);

    // Returns the height of the highest occupied row (0 if empty, up to BOARD_HEIGHT if row 0 is occupied).
    int getHighestOccupiedHeight() const;

    // Safely reads a grid cell, returning -1 if (row, col) is out of bounds.
    int getCell(int row, int col) const {
        if (row < 0 || row >= BOARD_HEIGHT || col < 0 || col >= BOARD_WIDTH) {
            return -1; // Invalid position
        }
        return grid[row][col];
    }

    // Draws the side walls and bottom frame around the board.
    void drawBorders(int leftX, int topY) const;

    // Redraws every cell inside the board at console position (leftX, topY).
    void draw(int leftX, int topY, bool useColor = true) const;
};