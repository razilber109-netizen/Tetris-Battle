#pragma once
#include "point.h"

// Identifies each of the 7 standard Tetromino shapes (0 = empty/none).
enum class TetrominoType {
    NONE = 0,
    I = 1,
    O = 2,
    T = 3,
    S = 4,
    Z = 5,
    J = 6,
    L = 7
};

// Every Tetromino is composed of exactly 4 blocks.
constexpr int BLOCKS_COUNT = 4;

// Returns the Windows console color code assigned to a given piece type.
int getColorForType(TetrominoType type);

// Represents a 4-block falling Tetris piece in board-local coordinates.
class Tetromino {
private:
    Point body[BLOCKS_COUNT]; // Block positions relative to the board's top-left corner.
    TetrominoType type;

    // Initializes the 4 block positions according to the piece type and spawn origin.
    void initShape(int startX, int startY);

public:
    Tetromino();
    Tetromino(TetrominoType _type, int startX = 4, int startY = 0);

    // Returns the numeric cell value (1..7) stored on the board when locked.
    int getType() { return (int)type; }
    int getColor();
    Point& getPoint(int index) { return body[index]; }

    // Movement helpers in board coordinates (+X right, +Y down).
    void move(int dirX, int dirY);
    void moveLeft()  { move(-1, 0); }
    void moveRight() { move(1, 0); }
    void moveDown()  { move(0, 1); }
    void moveUp()    { move(0, -1); }

    // Rotates the piece 90 degrees around its pivot block (body[1]).
    void rotateClockwise();
    void rotateCounterClockwise();

    // Renders or clears the piece on screen relative to the board's top-left corner.
    void draw(int boardLeftX, int boardTopY, bool useColor = true);
    void erase(int boardLeftX, int boardTopY);
};