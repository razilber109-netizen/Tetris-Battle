#pragma once
#include <cstddef>
#include <vector>
#include "Player.h"

// Replays a recorded sequence of cycle-stamped MoveRecords deterministically in -load mode.
class ReplayPlayer : public Player {
public:
    ReplayPlayer(int boardX, int boardY, PieceSequence& seq,
        const std::vector<MoveRecord>& recordedMoves,
        const char* playerLabel = "PLAYER");

    void init() override;

    // Ignores live keyboard input during replay.
    bool handleKeyPress(char, int* = nullptr) override { return false; }

    // Returns true if the next recorded move is scheduled for the given cycle.
    bool hasPendingCycleAction(int cycle) const override;

    // Consumes and executes the next recorded move for the given cycle.
    int executePendingCycleAction(int cycle) override;

private:
    const std::vector<MoveRecord>& moves;
    std::size_t nextMoveIndex = 0;
};
