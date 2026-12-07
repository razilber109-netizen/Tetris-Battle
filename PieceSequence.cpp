#include "PieceSequence.h"
#include <cstdlib>

PieceSequence::PieceSequence() {
    reset();
}

// Empties the stored sequence so the next match starts fresh.
void PieceSequence::reset() {
    sequence.clear();
}

// Uniformly picks one of the 7 Tetromino shapes at random.
TetrominoType PieceSequence::generateRandomType() {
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

// Extends the shared vector on demand until index exists, ensuring both players see the same piece.
TetrominoType PieceSequence::getPieceAt(size_t index) {
    while (sequence.size() <= index) {
        sequence.push_back(generateRandomType());
    }

    return sequence[index];
}