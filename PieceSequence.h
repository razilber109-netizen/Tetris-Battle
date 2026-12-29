#pragma once
#include <cstddef>
#include <vector>
#include "Tetromino.h"

// Represents a piece type together with its horizontal spawn column.
struct SpawnedPiece {
    TetrominoType type;
    int spawnX;
};

// Generates and stores a shared piece sequence so both players receive identical pieces in order.
class PieceSequence {
private:
    std::vector<SpawnedPiece> sequence; // Lazily grown or preloaded sequence of spawned pieces.
    bool fixedSequence = false;         // True when replaying from a loaded pieces.seq file.

public:
    PieceSequence() = default;

    // Returns the piece entry at the given 0-based index (generating on demand unless fixed).
    SpawnedPiece getPieceEntryAt(std::size_t index);

    // Returns the piece type at the given 0-based index, generating new pieces as needed.
    TetrominoType getPieceAt(std::size_t index);

    // Loads a fixed piece sequence for deterministic replay.
    void loadFixedSequence(const std::vector<SpawnedPiece>& entries);

    // Returns all pieces generated or loaded so far.
    const std::vector<SpawnedPiece>& getRecordedPieces() const { return sequence; }

    // Clears the sequence and returns to random generation mode.
    void reset();
};