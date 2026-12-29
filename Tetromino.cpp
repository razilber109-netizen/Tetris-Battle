#include "Tetromino.h"
#include "io_utils.h"

// Default constructor creates an empty placeholder piece with 0 active blocks.
Tetromino::Tetromino() : Tetromino(TetrominoType::NONE, 0, 0, ' ', 0) {}

Tetromino::Tetromino(TetrominoType _type, int startX, int startY)
    : type(_type), blockCount(BLOCKS_COUNT) {
    initShape(startX, startY);
}

Tetromino* createTetromino(TetrominoType type, int startX, int startY) {
    switch (type) {
    case TetrominoType::DRILL:
        return new DrillPiece(startX, startY);
    case TetrominoType::LASER:
        return new LaserPiece(startX, startY);
    default:
        return new Tetromino(type, startX, startY);
    }
}

// Helper constructor for empty or single-block pieces (skips initShape).
Tetromino::Tetromino(TetrominoType _type, int startX, int startY, char symbol, int count)
    : type(_type), blockCount(count) {
    if (blockCount > 0) {
        body[0].set(startX, startY, symbol);
    }
    for (int i = blockCount; i < BLOCKS_COUNT; ++i) {
        body[i].set(0, 0, ' ');
    }
}

// Places the 4 blocks for the selected shape; body[1] serves as the rotation pivot.
void Tetromino::initShape(int startX, int startY) {
    switch (type) {
    case TetrominoType::I:
        body[0].set(startX, startY);
        body[1].set(startX + 1, startY); // Pivot
        body[2].set(startX + 2, startY);
        body[3].set(startX + 3, startY);
        break;
    case TetrominoType::O:
        body[0].set(startX, startY);
        body[1].set(startX + 1, startY);
        body[2].set(startX, startY + 1);
        body[3].set(startX + 1, startY + 1);
        break;
    case TetrominoType::T:
        body[0].set(startX, startY);
        body[1].set(startX + 1, startY); // Pivot
        body[2].set(startX + 2, startY);
        body[3].set(startX + 1, startY + 1);
        break;
    case TetrominoType::S:
        body[0].set(startX + 1, startY);
        body[1].set(startX + 1, startY + 1); // Pivot
        body[2].set(startX + 2, startY);
        body[3].set(startX, startY + 1);
        break;
    case TetrominoType::Z:
        body[0].set(startX, startY);
        body[1].set(startX + 1, startY + 1); // Pivot
        body[2].set(startX + 1, startY);
        body[3].set(startX + 2, startY + 1);
        break;
    case TetrominoType::J:
        body[0].set(startX, startY);
        body[1].set(startX + 1, startY + 1); // Pivot
        body[2].set(startX, startY + 1);
        body[3].set(startX + 2, startY + 1);
        break;
    case TetrominoType::L:
        body[0].set(startX + 2, startY);
        body[1].set(startX + 1, startY + 1); // Pivot
        body[2].set(startX, startY + 1);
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

// Shifts all active blocks of the piece by (dirX, dirY).
void Tetromino::move(int dirX, int dirY) {
    for (int i = 0; i < blockCount; ++i) {
        body[i].move(dirX, dirY);
    }
}

// Rotates active blocks 90 degrees around body[1] in screen coordinates (+X right, +Y down).
// Clockwise: (dx, dy) -> (-dy, dx). Counter-clockwise: (dx, dy) -> (dy, -dx).
void Tetromino::rotate(bool clockwise) {
    if (!canRotate() || blockCount < 2) {
        return;
    }

    int px = body[1].getX();
    int py = body[1].getY();

    for (int i = 0; i < blockCount; ++i) {
        int dx = body[i].getX() - px;
        int dy = body[i].getY() - py;
        if (clockwise) {
            body[i].setX(px - dy);
            body[i].setY(py + dx);
        }
        else {
            body[i].setX(px + dy);
            body[i].setY(py - dx);
        }
    }
}

void Tetromino::rotateClockwise() {
    rotate(true);
}

void Tetromino::rotateCounterClockwise() {
    rotate(false);
}

// Maps each TetrominoType to its configured Windows console color.
int getColorForType(TetrominoType type) {
    switch (type) {
    case TetrominoType::I:     return COLOR_I;
    case TetrominoType::O:     return COLOR_O;
    case TetrominoType::T:     return COLOR_T;
    case TetrominoType::S:     return COLOR_S;
    case TetrominoType::Z:     return COLOR_Z;
    case TetrominoType::J:     return COLOR_J;
    case TetrominoType::L:     return COLOR_L;
    case TetrominoType::DRILL: return COLOR_DRILL;
    case TetrominoType::LASER: return COLOR_LASER;
    case TetrominoType::NONE:
    default:                   return COLOR_DEFAULT;
    }
}

int Tetromino::getColor() const {
    return getColorForType(type);
}

// Draws each block at its console position, applying color when color mode is active.
void Tetromino::draw(int boardLeftX, int boardTopY, bool useColor) const {
    if (isSilentMode()) return;
    if (useColor) {
        setTextColor(getColor());
    }
    for (int i = 0; i < blockCount; ++i) {
        Point screenPoint(boardLeftX + body[i].getX(), boardTopY + body[i].getY(), body[i].getChar());
        screenPoint.draw();
    }
    if (useColor) {
        resetTextColor();
    }
}

// Clears each block from the screen by drawing spaces over its current position.
void Tetromino::erase(int boardLeftX, int boardTopY) const {
    if (isSilentMode()) return;
    for (int i = 0; i < blockCount; ++i) {
        Point screenPoint(boardLeftX + body[i].getX(), boardTopY + body[i].getY(), ' ');
        screenPoint.draw();
    }
}