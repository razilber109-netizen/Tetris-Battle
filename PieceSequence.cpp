#include "PieceSequence.h"
#include <cstdlib>

PieceSequence::PieceSequence() {
    reset();
}

void PieceSequence::reset() {
    sequence.clear();
}

TetrominoType PieceSequence::generateRandomType() const {
    int randomVal = rand() % 7;

    switch (randomVal) {
        case 0: return TetrominoType::I;
        case 1: return TetrominoType::O;
        case 2: return TetrominoType::T;
        case 3: return TetrominoType::S;
        case 4: return TetrominoType::Z;
        case 5: return TetrominoType::J;
        case 6: return TetrominoType::L;
        default: return TetrominoType::I;
    }
}

TetrominoType PieceSequence::getPieceAt(size_t index) {

    while (sequence.size() <= index) {
        sequence.push_back(generateRandomType());
    }

    return sequence[index];
}