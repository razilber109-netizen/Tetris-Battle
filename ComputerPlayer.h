#pragma once
#include "Player.h"

// Controls the AI decision quality for a computer-controlled player.
enum class Difficulty {
    BEST,   // Always picks the highest-scoring placement according to the heuristic.
    GOOD,   // Plays optimally except for a random suboptimal move roughly every 35 pieces.
    NOVICE  // Plays suboptimally roughly every 8 pieces and places special blocks randomly.
};

// AI-controlled player that evaluates candidate placements and executes moves over ticks.
class ComputerPlayer : public Player {
public:
    ComputerPlayer(int boardX, int boardY, PieceSequence& seq,
        Difficulty diff, const char* playerLabel = "COMPUTER");

    void init() override;

    // Ignores keyboard input so human key presses never move the computer player.
    bool handleKeyPress(char, int* = nullptr) override { return false; }

    // Plans a move if needed, then rotates, shifts, or hard-drops one step per action interval.
    int performTickAction() override;

    bool isComputer() const override { return true; }

    Difficulty getDifficulty() const { return difficulty; }

    // Scores a board state using height, completed lines, holes, and bumpiness (higher is better).
    static double evaluateBoard(const Board& simBoard, int linesCleared);

protected:
    void spawnNewPiece() override;

private:
    struct CandidateMove {
        int rotations; // Number of clockwise 90-degree rotations (0..3).
        int targetX;   // Desired getPoint(0).getX() before dropping.
        double score;  // Heuristic score after simulating this drop.
    };

    Difficulty difficulty;
    bool hasPlannedMove;
    int targetRotations;
    int targetX;
    int rotationsDone;
    int actionTickCounter;

    // Clears the current AI move plan and resets step counters.
    void resetMovePlan();

    // Evaluates all reachable placements and stores the selected target move.
    void chooseMove();

    // Simulates dropping a piece on a copied board and returns its resulting heuristic score.
    double simulateAndScore(const Tetromino& rotatedPiece);
};
