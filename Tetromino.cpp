#include "Tetromino.h"
#include "GameConfig.h"
#include "io_utils.h"

// Default constructor creates an empty placeholder piece.
Tetromino::Tetromino() : Tetromino(TetrominoType::NONE, 0, 0) {}

Tetromino::Tetromino(TetrominoType _type, int startX, int startY) : type(_type) {
    initShape(startX, startY);
}

// Places the 4 blocks for the selected shape; body[1] serves as the rotation pivot.
void Tetromino::initShape(int startX, int startY) {
    switch (type) {
        case TetrominoType::I:
            body[0].set(startX,     startY);
            body[1].set(startX + 1, startY); // Pivot
            body[2].set(startX + 2, startY);
            body[3].set(startX + 3, startY);
            break;
        case TetrominoType::O:
            body[0].set(startX,     startY);
            body[1].set(startX + 1, startY);
            body[2].set(startX,     startY + 1);
            body[3].set(startX + 1, startY + 1);
            break;
        case TetrominoType::T:
            body[0].set(startX,     startY);
            body[1].set(startX + 1, startY); // Pivot
            body[2].set(startX + 2, startY);
            body[3].set(startX + 1, startY + 1);
            break;
        case TetrominoType::S:
            body[0].set(startX + 1, startY);
            body[1].set(startX + 1, startY + 1); // Pivot
            body[2].set(startX + 2, startY);
            body[3].set(startX,     startY + 1);
            break;
        case TetrominoType::Z:
            body[0].set(startX,     startY);
            body[1].set(startX + 1, startY + 1); // Pivot
            body[2].set(startX + 1, startY);
            body[3].set(startX + 2, startY + 1);
            break;
        case TetrominoType::J:
            body[0].set(startX,     startY);
            body[1].set(startX + 1, startY + 1); // Pivot
            body[2].set(startX,     startY + 1);
            body[3].set(startX + 2, startY + 1);
            break;
        case TetrominoType::L:
            body[0].set(startX + 2, startY);
            body[1].set(startX + 1, startY + 1); // Pivot
            body[2].set(startX,     startY + 1);
            body[3].set(startX + 2, startY + 1);
            break;
        case TetrominoType::NONE:
        default:
            for (int i = 0; i < BLOCKS_COUNT; ++i) {
                body[i].set(0, 0, ' ');
            }
            break;
    }
}

// Shifts all 4 blocks of the piece by (dirX, dirY).
void Tetromino::move(int dirX, int dirY) {
    for (int i = 0; i < BLOCKS_COUNT; ++i) {
        body[i].move(dirX, dirY);
    }
}

// Rotates 90 degrees clockwise in screen coordinates (+X right, +Y down): (dx, dy) -> (-dy, dx).
void Tetromino::rotateClockwise() {
    if (type == TetrominoType::O || type == TetrominoType::NONE) return;

    // Block 1 is the pivot used to calculate the rotation of every block.
    int px = body[1].getX();
    int py = body[1].getY();

    for (int i = 0; i < BLOCKS_COUNT; ++i) {
        int dx = body[i].getX() - px;
        int dy = body[i].getY() - py;
        body[i].setX(px - dy);
        body[i].setY(py + dx);
    }
}

// Rotates 90 degrees counter-clockwise in screen coordinates: (dx, dy) -> (dy, -dx).
void Tetromino::rotateCounterClockwise() {
    if (type == TetrominoType::O || type == TetrominoType::NONE) return;

    int px = body[1].getX();
    int py = body[1].getY();

    for (int i = 0; i < BLOCKS_COUNT; ++i) {
        int dx = body[i].getX() - px;
        int dy = body[i].getY() - py;
        body[i].setX(px + dy);
        body[i].setY(py - dx);
    }
}

// Maps each TetrominoType to its configured Windows console color.
int getColorForType(TetrominoType type) {
    switch (type) {
        case TetrominoType::I: return COLOR_I;
        case TetrominoType::O: return COLOR_O;
        case TetrominoType::T: return COLOR_T;
        case TetrominoType::S: return COLOR_S;
        case TetrominoType::Z: return COLOR_Z;
        case TetrominoType::J: return COLOR_J;
        case TetrominoType::L: return COLOR_L;
        case TetrominoType::NONE:
        default:               return COLOR_DEFAULT;
    }
}

int Tetromino::getColor() {
    return getColorForType(type);
}

// Draws each block at its console position, applying color when color mode is active.
void Tetromino::draw(int boardLeftX, int boardTopY, bool useColor) {
    if (useColor) {
        setTextColor(getColor());
    }
    for (int i = 0; i < BLOCKS_COUNT; ++i) {
        Point screenPoint(boardLeftX + body[i].getX(), boardTopY + body[i].getY(), body[i].getChar());
        screenPoint.draw();
    }
    if (useColor) {
        resetTextColor();
    }
}

// Clears each block from the screen by drawing spaces over its current position.
void Tetromino::erase(int boardLeftX, int boardTopY) {
    for (int i = 0; i < BLOCKS_COUNT; ++i) {
        Point screenPoint(boardLeftX + body[i].getX(), boardTopY + body[i].getY(), ' ');
        screenPoint.draw();
    }
}