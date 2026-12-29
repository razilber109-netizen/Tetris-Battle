#include "ComputerPlayer.h"
#include <cstdlib>
#include <cmath>

// Standard Tetris heuristic weights (higher total score = better board state).
static constexpr double WEIGHT_HEIGHT = -0.51;
static constexpr double WEIGHT_LINES = 0.76;
static constexpr double WEIGHT_HOLES = -0.36;
static constexpr double WEIGHT_BUMPINESS = -0.18;

// Average frequency of intentional suboptimal moves for non-BEST difficulties.
static constexpr int GOOD_MISTAKE_ONE_IN = 35;
static constexpr int NOVICE_MISTAKE_ONE_IN = 8;

// Number of game ticks (SLEEP_MS intervals) between consecutive AI actions.
static constexpr int AI_ACTION_TICKS = 2;

// Maximum candidate placements stored (up to 4 rotations x BOARD_WIDTH columns).
static constexpr int MAX_CANDIDATES = 4 * BOARD_WIDTH;

ComputerPlayer::ComputerPlayer(int boardX, int boardY, PieceSequence& seq,
    Difficulty diff, const char* playerLabel)
    : Player(boardX, boardY, seq, playerLabel),
    difficulty(diff),
    hasPlannedMove(false),
    targetRotations(0),
    targetX(0),
    rotationsDone(0),
    actionTickCounter(0) {}

void ComputerPlayer::resetMovePlan() {
    hasPlannedMove = false;
    rotationsDone = 0;
    actionTickCounter = 0;
}

void ComputerPlayer::init() {
    Player::init();
    resetMovePlan();
}

void ComputerPlayer::spawnNewPiece() {
    Player::spawnNewPiece();
    resetMovePlan();
}

// Evaluates a board state using aggregate height, cleared lines, holes, and bumpiness.
double ComputerPlayer::evaluateBoard(const Board& simBoard, int linesCleared) {
    int heights[BOARD_WIDTH] = {};
    int aggregateHeight = 0;
    int holes = 0;

    for (int col = 0; col < BOARD_WIDTH; ++col) {
        bool seenBlock = false;
        for (int row = 0; row < BOARD_HEIGHT; ++row) {
            if (simBoard.getCell(row, col) != EMPTY_CELL) {
                if (!seenBlock) {
                    heights[col] = BOARD_HEIGHT - row;
                    aggregateHeight += heights[col];
                    seenBlock = true;
                }
            }
            else if (seenBlock) {
                holes++;
            }
        }
    }

    int bumpiness = 0;
    for (int col = 0; col < BOARD_WIDTH - 1; ++col) {
        bumpiness += std::abs(heights[col] - heights[col + 1]);
    }

    return WEIGHT_HEIGHT * aggregateHeight
        + WEIGHT_LINES * linesCleared
        + WEIGHT_HOLES * holes
        + WEIGHT_BUMPINESS * bumpiness;
}

// Drops a copy of rotatedPiece on a temporary copy of the board and scores the outcome.
double ComputerPlayer::simulateAndScore(const Tetromino& rotatedPiece) {
    Board simBoard = board;
    Tetromino* dropPiece = rotatedPiece.clone();

    while (simBoard.isValidPosition(*dropPiece, 0, 1)) {
        dropPiece->move(0, 1);
    }

    int linesCleared = 0;

    if (dropPiece->canDrill()) {
        // Drill clears every cell below its landing spot down to the floor, then disappears.
        int x = dropPiece->getPoint(0).getX();
        int y = dropPiece->getPoint(0).getY();
        for (int r = y + 1; r < BOARD_HEIGHT; ++r) {
            simBoard.clearCell(r, x);
        }
    }
    else if (dropPiece->clearsRowOnLock()) {
        // Laser clears its landing row and shifts rows above downward.
        int y = dropPiece->getPoint(0).getY();
        simBoard.clearRow(y);
        linesCleared = 1;
    }
    else {
        simBoard.lockPiece(*dropPiece);
        linesCleared = simBoard.clearFullLines();
    }

    delete dropPiece;
    return evaluateBoard(simBoard, linesCleared);
}

// Enumerates reachable (rotation, column) placements and picks the move for this difficulty.
void ComputerPlayer::chooseMove() {
    CandidateMove candidates[MAX_CANDIDATES];
    int count = 0;
    int bestIndex = 0;

    bool isSpecial = currentPiece->canDrill() || currentPiece->clearsRowOnLock();
    int maxRotations = currentPiece->canRotate() ? 4 : 1;

    Tetromino* rotBase = currentPiece->clone();

    for (int r = 0; r < maxRotations; ++r) {
        if (r > 0) {
            rotBase->rotateClockwise();
            // Stop testing further rotations if this rotation collides at the current position.
            if (!board.isValidPosition(*rotBase, 0, 0)) {
                break;
            }
        }

        // Slide a working copy as far left as possible, then sweep right across every valid column.
        Tetromino* candidate = rotBase->clone();
        while (board.isValidPosition(*candidate, -1, 0)) {
            candidate->move(-1, 0);
        }

        while (board.isValidPosition(*candidate, 0, 0)) {
            if (count < MAX_CANDIDATES) {
                double moveScore = simulateAndScore(*candidate);
                candidates[count] = { r, candidate->getPoint(0).getX(), moveScore };
                if (count == 0 || moveScore > candidates[bestIndex].score) {
                    bestIndex = count;
                }
                count++;
            }

            if (!board.isValidPosition(*candidate, 1, 0)) {
                break;
            }
            candidate->move(1, 0);
        }

        delete candidate;
    }

    delete rotBase;

    // Fallback if no candidate could be recorded.
    if (count == 0) {
        targetRotations = 0;
        targetX = currentPiece->getPoint(0).getX();
        return;
    }

    int chosenIndex = bestIndex;

    if (difficulty == Difficulty::NOVICE && isSpecial) {
        chosenIndex = std::rand() % count;
    }
    else {
        int mistakeOneIn = 0;
        if (difficulty == Difficulty::NOVICE) {
            mistakeOneIn = NOVICE_MISTAKE_ONE_IN;
        }
        else if (difficulty == Difficulty::GOOD) {
            mistakeOneIn = GOOD_MISTAKE_ONE_IN;
        }

        if (mistakeOneIn > 0 && count > 1 && (std::rand() % mistakeOneIn == 0)) {
            int randIdx = std::rand() % count;
            chosenIndex = (randIdx == bestIndex) ? (randIdx + 1) % count : randIdx;
        }
    }

    targetRotations = candidates[chosenIndex].rotations;
    targetX = candidates[chosenIndex].targetX;
} 

// Executes one AI step every AI_ACTION_TICKS ticks: rotate, shift toward targetX, then hard drop.
int ComputerPlayer::performTickAction() {
    if (gameOver || currentPiece == nullptr || currentPiece->isDrilling()) {
        return 0;
    }

    actionTickCounter++;
    if (actionTickCounter < AI_ACTION_TICKS) {
        return 0;
    }
    actionTickCounter = 0;

    if (!hasPlannedMove) {
        chooseMove();
        rotationsDone = 0;
        hasPlannedMove = true;
    }

    if (rotationsDone < targetRotations) {
        bool rotated = false;
        executeAction(MoveAction::ROTATE_CW, &rotated);
        if (!rotated) {
            // Replan from the piece's current position and orientation if blocked.
            hasPlannedMove = false;
            rotationsDone = 0;
            return 0;
        }
        rotationsDone++;
        return 0;
    }

    int currentX = currentPiece->getPoint(0).getX();
    if (currentX < targetX) {
        if (board.isValidPosition(*currentPiece, 1, 0)) {
            executeAction(MoveAction::RIGHT);
            return 0;
        }
    }
    else if (currentX > targetX) {
        if (board.isValidPosition(*currentPiece, -1, 0)) {
            executeAction(MoveAction::LEFT);
            return 0;
        }
    }

    return executeAction(MoveAction::HARD_DROP);
}