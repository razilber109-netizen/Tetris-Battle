#pragma once
#include "Point.h"
#include <vector>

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

class Tetromino {
public:
    static constexpr int MATRIX_SIZE = 4;

private:
    int x;
    int y;
    TetrominoType type;
    int rotationState;
    int shape[MATRIX_SIZE][MATRIX_SIZE];
    void initShapeMatrix();

public:
    Tetromino();

    Tetromino(TetrominoType _type, int startX = 3, int startY = 0);

    int getX() const { return x; }
    int getY() const { return y; }
    int getType() const { return static_cast<int>(type); }
    int getCell(int row, int col) const { return shape[row][col]; }


    void moveLeft() { x--; }
    void moveRight() { x++; }
    void moveDown() { y++; }
    void moveUp() { y--; }


    void rotateClockwise();
    void rotateCounterClockwise();

    void draw(int boardLeftX, int boardTopY) const;
    void erase(int boardLeftX, int boardTopY) const;
};