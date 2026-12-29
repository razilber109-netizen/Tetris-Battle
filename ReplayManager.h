#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "PieceSequence.h"
#include "RunConfig.h"

// Player actions recorded in a.moves and b.moves.
enum class MoveAction {
    LEFT,
    RIGHT,
    ROTATE_CW,
    ROTATE_CCW,
    SOFT_DROP,
    HARD_DROP
};

// A single timed player action at a 0-based game loop cycle.
struct MoveRecord {
    int cycle = 0;
    MoveAction action = MoveAction::LEFT;
};

// The two distinct empty columns (0..9) for a garbage attack.
struct GarbageGaps {
    int hole1 = 0;
    int hole2 = 1;
};

// Final match summary stored in expected.result.
struct MatchResult {
    std::string winner;
    int endCycle = 0;
    int p1Height = 0;
    int p1Score = 0;
    int p2Height = 0;
    int p2Score = 0;
};

// Converts between TetrominoType and its text token in pieces.seq.
std::string pieceTypeToString(TetrominoType type);
bool stringToPieceType(const std::string& text, TetrominoType& outType);

// Converts between MoveAction and its text token in a.moves / b.moves.
std::string moveActionToString(MoveAction action);
bool stringToMoveAction(const std::string& text, MoveAction& outAction);

// Handles recording, saving, loading, and comparing deterministic replay files.
class ReplayManager {
private:
    std::vector<MoveRecord> playerAMoves;
    std::vector<MoveRecord> playerBMoves;
    std::vector<GarbageGaps> garbageGaps;
    std::size_t garbageReadIndex = 0;
    MatchResult expectedResult;

public:
    ReplayManager() = default;

    // Resets all recorded/loaded replay data and counters.
    void clear();

    // Appends a player move at the given cycle.
    void recordMove(bool isPlayerA, int cycle, MoveAction action);

    // Appends the two gap columns used for a garbage attack.
    void recordGarbageGaps(int hole1, int hole2);

    // Reads the next recorded garbage gap pair in chronological order.
    bool getNextGarbageGaps(int& outHole1, int& outHole2);

    const std::vector<MoveRecord>& getPlayerAMoves() const { return playerAMoves; }
    const std::vector<MoveRecord>& getPlayerBMoves() const { return playerBMoves; }
    const MatchResult& getExpectedResult() const { return expectedResult; }

    // Writes pieces.seq, a.moves, b.moves, and expected.result into config's folder.
    bool saveAll(const RunConfig& config,
        const std::vector<SpawnedPiece>& pieces,
        const MatchResult& result,
        std::string& outError) const;

    // Loads pieces.seq, a.moves, b.moves, and expected.result from config's folder.
    bool loadAll(const RunConfig& config,
        std::vector<SpawnedPiece>& outPieces,
        std::string& outError);

    // Compares all 6 MatchResult fields; returns true if identical, or writes a diff summary to outDiff.
    static bool compareResults(const MatchResult& expected,
        const MatchResult& actual,
        std::string& outDiff);
};
