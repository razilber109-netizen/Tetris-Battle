#pragma once
#include "Point.h"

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
    static constexpr int BLOCKS_COUNT = 4;

private:
    Point body[BLOCKS_COUNT];
    TetrominoType type;

    void initShape(int startX, int startY);

public:
    Tetromino();
    Tetromino(TetrominoType _type, int startX = 4, int startY = 0);

    int getType() const { return static_cast<int>(type); }
    int getColor() const;
    static int getColorForType(TetrominoType type);
    const Point& getPoint(int index) const { return body[index]; }

    void move(int dirX, int dirY);
    void moveLeft()  { move(-1, 0); }
    void moveRight() { move(1, 0); }
    void moveDown()  { move(0, 1); }
    void moveUp()    { move(0, -1); }

    void rotateClockwise();
    void rotateCounterClockwise();

    void draw(int boardLeftX, int boardTopY, bool useColor = true) const;
    void erase(int boardLeftX, int boardTopY) const;
};