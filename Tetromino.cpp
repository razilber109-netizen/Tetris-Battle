#include "Tetromino.h"
#include <cstring>


Tetromino::Tetromino() : Tetromino(TetrominoType::NONE, 0, 0) {}

Tetromino::Tetromino(TetrominoType _type, int startX, int startY)
    : x(startX), y(startY), type(_type), rotationState(0) {
    initShapeMatrix();
}


void Tetromino::initShapeMatrix() {
    // איפוס המטריצה
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            shape[r][c] = 0;
        }
    }

    int t = static_cast<int>(type);

    switch (type) {
        case TetrominoType::I:
            shape[1][0] = t; shape[1][1] = t; shape[1][2] = t; shape[1][3] = t;
            break;
        case TetrominoType::O:
            shape[1][1] = t; shape[1][2] = t;
            shape[2][1] = t; shape[2][2] = t;
            break;
        case TetrominoType::T:
            shape[1][1] = t;
            shape[2][0] = t; shape[2][1] = t; shape[2][2] = t;
            break;
        case TetrominoType::S:
            shape[1][1] = t; shape[1][2] = t;
            shape[2][0] = t; shape[2][1] = t;
            break;
        case TetrominoType::Z:
            shape[1][0] = t; shape[1][1] = t;
            shape[2][1] = t; shape[2][2] = t;
            break;
        case TetrominoType::J:
            shape[1][0] = t;
            shape[2][0] = t; shape[2][1] = t; shape[2][2] = t;
            break;
        case TetrominoType::L:
            shape[1][2] = t;
            shape[2][0] = t; shape[2][1] = t; shape[2][2] = t;
            break;
        case TetrominoType::NONE:
        default:
            break;
    }
}


void Tetromino::rotateClockwise() {
    if (type == TetrominoType::O) return;

    int temp[MATRIX_SIZE][MATRIX_SIZE];
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            temp[c][MATRIX_SIZE - 1 - r] = shape[r][c];
        }
    }
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            shape[r][c] = temp[r][c];
        }
    }
    rotationState = (rotationState + 1) % 4;
}


void Tetromino::rotateCounterClockwise() {
    if (type == TetrominoType::O) return;

    int temp[MATRIX_SIZE][MATRIX_SIZE];
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            temp[MATRIX_SIZE - 1 - c][r] = shape[r][c];
        }
    }
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            shape[r][c] = temp[r][c];
        }
    }
    rotationState = (rotationState + 3) % 4;
}

void Tetromino::draw(int boardLeftX, int boardTopY) const {
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            if (shape[r][c] != 0) {
                Point p(boardLeftX + x + c, boardTopY + y + r, '#');
                p.draw();
            }
        }
    }
}

void Tetromino::erase(int boardLeftX, int boardTopY) const {
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            if (shape[r][c] != 0) {
                Point p(boardLeftX + x + c, boardTopY + y + r, ' ');
                p.draw();
            }
        }
    }
}