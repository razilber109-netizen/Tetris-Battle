#pragma once
#include <vector>
#include "Tetromino.h"

class PieceSequence {
private:
    std::vector<TetrominoType> sequence;
    TetrominoType generateRandomType() const;

public:

    PieceSequence();

    TetrominoType getPieceAt(size_t index);

    void reset();
};