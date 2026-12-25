#include "PieceSequence.h"
#include "GameConfig.h"
#include <cstdlib>

// Picks a special block (probabilities from GameConfig.h) or one of the 7 standard shapes.
static TetrominoType generateRandomType() {
    static constexpr int NUM_STANDARD_PIECES = 7;
    static constexpr TetrominoType STANDARD_PIECES[NUM_STANDARD_PIECES] = {
        TetrominoType::I,
        TetrominoType::O,
        TetrominoType::T,
        TetrominoType::S,
        TetrominoType::Z,
        TetrominoType::J,
        TetrominoType::L
    };

    int chance = std::rand() % 100;

    if (chance < DRILL_PROBABILITY) {
        return TetrominoType::DRILL;
    }
    if (chance < DRILL_PROBABILITY + LASER_PROBABILITY) {
        return TetrominoType::LASER;
    }

    return STANDARD_PIECES[std::rand() % NUM_STANDARD_PIECES];
}

// Empties the stored sequence so the next match starts fresh.
void PieceSequence::reset() {
    sequence.clear();
}

// Extends the shared vector on demand until index exists, ensuring both players see the same piece.
TetrominoType PieceSequence::getPieceAt(std::size_t index) {
    while (sequence.size() <= index) {
        sequence.push_back(generateRandomType());
    }

    return sequence[index];
}