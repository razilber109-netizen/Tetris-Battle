#pragma once
#include <vector>
#include "Tetromino.h"

// Generates and stores a shared piece sequence so both players receive identical pieces in order.
class PieceSequence {
private:
    std::vector<TetrominoType> sequence; // Lazily grown history of generated piece types.
    TetrominoType generateRandomType();

public:
    PieceSequence();

    // Returns the piece at the given 0-based index, generating new pieces as needed.
    TetrominoType getPieceAt(size_t index);

    // Clears the sequence when starting a new match.
    void reset();
};