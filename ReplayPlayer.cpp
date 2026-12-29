#include "ReplayPlayer.h"

ReplayPlayer::ReplayPlayer(int boardX, int boardY, PieceSequence& seq,
    const std::vector<MoveRecord>& recordedMoves,
    const char* playerLabel)
    : Player(boardX, boardY, seq, playerLabel),
    moves(recordedMoves),
    nextMoveIndex(0) {}

void ReplayPlayer::init() {
    Player::init();
    nextMoveIndex = 0;
}

bool ReplayPlayer::hasPendingCycleAction(int cycle) const {
    return !gameOver && nextMoveIndex < moves.size() && moves[nextMoveIndex].cycle == cycle;
}

int ReplayPlayer::executePendingCycleAction(int cycle) {
    if (!hasPendingCycleAction(cycle)) {
        return 0;
    }

    MoveAction action = moves[nextMoveIndex].action;
    ++nextMoveIndex;
    return executeAction(action);
}
