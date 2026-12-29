#pragma once
#include <vector>
#include "Player.h"

// Controls the AI decision quality for a computer-controlled player.
enum class Difficulty {
    BEST,   // Uses full one-piece lookahead and always picks the highest-scoring placement.
    GOOD,   // Uses partial lookahead and picks a random suboptimal placement roughly 1 in 35 pieces.
    NOVICE  // Uses immediate board scoring, picks a random suboptimal placement ~1 in 8 pieces, and places special blocks randomly.
};

// AI-controlled player that evaluates candidate placements and executes moves over ticks.
class ComputerPlayer : public Player {
public:
    ComputerPlayer(int boardX, int boardY, PieceSequence& seq,
        Difficulty diff, const char* playerLabel = "COMPUTER");

    void init() override;

    // Ignores keyboard input so human key presses never move the computer player.
    bool handleKeyPress(char, int* = nullptr) override { return false; }

    // Plans a reachable move and performs one action; gravity handles the drop.
    int performTickAction(int gravityTickCounter = 0,
        int ticksPerStep = TICKS_PER_STEP) override;

    bool isComputer() const override { return true; }

    Difficulty getDifficulty() const { return difficulty; }

    // Scores a board state using height, completed lines, holes, and bumpiness (higher is better).
    static double evaluateBoard(const Board& simBoard, int linesCleared);

protected:
    void spawnNewPiece() override;

private:
    enum class PlannedAction {
        LEFT,
        RIGHT,
        ROTATE_CW,
        WAIT
    };

    struct CandidateMove {
        int rotations; // Orientation used to identify equivalent landing states.
        int targetX;   // Horizontal coordinate of the landing or Drill impact.
        int targetY;   // Landing row used to identify duplicate routes.
        double score;  // Current-board score combined with the next-piece lookahead.
        int pathCost;  // Route length plus a penalty for changing horizontal direction.
        std::vector<PlannedAction> actions;
    };

    Difficulty difficulty;
    bool hasPlannedMove;
    int actionTickCounter;
    std::vector<PlannedAction> plannedActions;
    std::size_t nextPlannedAction;
    int plannedGravityPhase;
    int plannedTicksPerStep;

    // Clears the current AI move plan and resets step counters.
    void resetMovePlan();

    // Finds legal placements using the current gravity phase and stores the selected action route.
    void chooseMove(int gravityTickCounter, int ticksPerStep);

    // Simulates a drop on sourceBoard, writes the resulting board, and returns its heuristic score.
    double simulateAndScore(const Board& sourceBoard, const Tetromino& rotatedPiece,
        Board& resultingBoard) const;

    // Finds the best one-piece placement score for the supplied board and piece type.
    double bestPlacementScore(const Board& sourceBoard, TetrominoType pieceType) const;
};
