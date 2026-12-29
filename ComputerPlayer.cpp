#include "ComputerPlayer.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <limits>
#include <memory>
#include <queue>

// Standard Tetris heuristic weights (higher total score = better board state).
static constexpr double WEIGHT_HEIGHT = -0.51;
static constexpr double WEIGHT_LINES = 0.76;
static constexpr double WEIGHT_HOLES = -0.36;
static constexpr double WEIGHT_BUMPINESS = -0.18;
static constexpr double LOOKAHEAD_WEIGHT = 0.75;
static constexpr double NO_PLACEMENT_SCORE = -100000.0;

// Average frequency of intentional suboptimal moves for non-BEST difficulties.
static constexpr int GOOD_MISTAKE_ONE_IN = 35;
static constexpr int NOVICE_MISTAKE_ONE_IN = 8;

// Number of game ticks (SLEEP_MS intervals) between consecutive AI actions.
static constexpr int AI_ACTION_TICKS = 2;

ComputerPlayer::ComputerPlayer(int boardX, int boardY, PieceSequence& seq,
    Difficulty diff, const char* playerLabel)
    : Player(boardX, boardY, seq, playerLabel),
    difficulty(diff),
    hasPlannedMove(false),
    actionTickCounter(0),
    plannedActions(),
    nextPlannedAction(0),
    plannedGravityPhase(0),
    plannedTicksPerStep(0) {}

void ComputerPlayer::resetMovePlan() {
    hasPlannedMove = false;
    actionTickCounter = 0;
    plannedActions.clear();
    nextPlannedAction = 0;
    plannedGravityPhase = 0;
    plannedTicksPerStep = 0;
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

// Simulates a drop on a board copy and returns the resulting board's heuristic score.
double ComputerPlayer::simulateAndScore(const Board& sourceBoard,
    const Tetromino& rotatedPiece, Board& resultingBoard) const {
    resultingBoard = sourceBoard;
    Tetromino* dropPiece = rotatedPiece.clone();

    while (resultingBoard.isValidPosition(*dropPiece, 0, 1)) {
        dropPiece->move(0, 1);
    }

    int linesCleared = 0;

    if (dropPiece->canDrill()) {
        // Drill clears every cell below its landing spot down to the floor, then disappears.
        int x = dropPiece->getPoint(0).getX();
        int y = dropPiece->getPoint(0).getY();
        for (int r = y + 1; r < BOARD_HEIGHT; ++r) {
            resultingBoard.clearCell(r, x);
        }
    }
    else if (dropPiece->clearsRowOnLock()) {
        // Laser clears its landing row and shifts rows above downward.
        int y = dropPiece->getPoint(0).getY();
        resultingBoard.clearRow(y);
        linesCleared = 1;
    }
    else {
        resultingBoard.lockPiece(*dropPiece);
        linesCleared = resultingBoard.clearFullLines();
    }

    delete dropPiece;
    return evaluateBoard(resultingBoard, linesCleared);
}

// Scores the best landing for one upcoming piece; impossible spawns indicate an immediate loss.
double ComputerPlayer::bestPlacementScore(const Board& sourceBoard, TetrominoType pieceType) const {
    Tetromino* piece = createTetromino(pieceType, SPAWN_X, SPAWN_Y);

    if (!sourceBoard.isValidPosition(*piece, 0, 0)) {
        delete piece;
        return NO_PLACEMENT_SCORE;
    }

    double bestScore = NO_PLACEMENT_SCORE;
    const int maxRotations = piece->canRotate() ? 4 : 1;

    for (int rotation = 0; rotation < maxRotations; ++rotation) {
        if (rotation > 0) {
            piece->rotateClockwise();
            if (!sourceBoard.isValidPosition(*piece, 0, 0)) {
                break;
            }
        }
        if (!sourceBoard.isValidPosition(*piece, 0, 0)) {
            continue;
        }

        Tetromino* candidate = piece->clone();
        while (sourceBoard.isValidPosition(*candidate, -1, 0)) {
            candidate->move(-1, 0);
        }

        while (sourceBoard.isValidPosition(*candidate, 0, 0)) {
            Board resultingBoard;
            const double score = simulateAndScore(sourceBoard, *candidate, resultingBoard);
            if (score > bestScore) {
                bestScore = score;
            }

            if (!sourceBoard.isValidPosition(*candidate, 1, 0)) {
                break;
            }
            candidate->move(1, 0);
        }
        delete candidate;
    }

    delete piece;
    return bestScore;
}

// Searches placements reachable through legal actions while simulating the actual gravity cadence.
void ComputerPlayer::chooseMove(int gravityTickCounter, int ticksPerStep) {
    std::vector<CandidateMove> candidates;
    plannedTicksPerStep = ticksPerStep;
    plannedGravityPhase = gravityTickCounter % ticksPerStep;
    int bestIndex = 0;

    auto scoreBoard = [this](const Board& resultingBoard, double currentScore) {
        if (difficulty == Difficulty::NOVICE) {
            return currentScore;
        }

        const double nextScore = bestPlacementScore(resultingBoard, getNextPieceType());
        if (nextScore == NO_PLACEMENT_SCORE) {
            return NO_PLACEMENT_SCORE;
        }

        const double lookaheadWeight = difficulty == Difficulty::BEST
            ? LOOKAHEAD_WEIGHT
            : LOOKAHEAD_WEIGHT * 0.35;
        return currentScore + lookaheadWeight * nextScore;
    };

    {
        struct SearchNode {
            std::unique_ptr<Tetromino> piece;
            int orientation;
            int gravityPhase;
            int lastHorizontalDirection;
            int pathCost;
            std::vector<PlannedAction> actions;
        };
        struct PendingNode {
            int cost;
            std::size_t nodeIndex;
            bool operator<(const PendingNode& other) const { return cost > other.cost; }
        };

        static constexpr int ACTION_COST = 10;
        static constexpr int DIRECTION_CHANGE_PENALTY = 20;
        const int rotationCount = currentPiece->canRotate() ? 4 : 1;
        ticksPerStep = (ticksPerStep > 0 && ticksPerStep <= TICKS_PER_STEP)
            ? ticksPerStep : TICKS_PER_STEP;
        gravityTickCounter %= ticksPerStep;

        int bestCosts[BOARD_WIDTH][BOARD_HEIGHT][4][TICKS_PER_STEP][3];
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            for (int y = 0; y < BOARD_HEIGHT; ++y) {
                for (int orientation = 0; orientation < 4; ++orientation) {
                    for (int phase = 0; phase < TICKS_PER_STEP; ++phase) {
                        for (int direction = 0; direction < 3; ++direction) {
                            bestCosts[x][y][orientation][phase][direction] =
                                std::numeric_limits<int>::max();
                        }
                    }
                }
            }
        }

        std::vector<SearchNode> nodes;
        std::priority_queue<PendingNode> pending;
        const int startX = currentPiece->getPoint(0).getX();
        const int startY = currentPiece->getPoint(0).getY();
        bestCosts[startX][startY][0][gravityTickCounter][0] = 0;
        nodes.push_back({ std::unique_ptr<Tetromino>(currentPiece->clone()), 0,
            gravityTickCounter, 0, 0, {} });
        pending.push({ 0, 0 });

        const PlannedAction possibleActions[] = {
            PlannedAction::LEFT, PlannedAction::RIGHT,
            PlannedAction::ROTATE_CW, PlannedAction::WAIT
        };

        while (!pending.empty()) {
            const PendingNode pendingNode = pending.top();
            pending.pop();
            const SearchNode& node = nodes[pendingNode.nodeIndex];
            const int nodeX = node.piece->getPoint(0).getX();
            const int nodeY = node.piece->getPoint(0).getY();
            if (pendingNode.cost != bestCosts[nodeX][nodeY][node.orientation]
                [node.gravityPhase][node.lastHorizontalDirection]) {
                continue;
            }

            std::unique_ptr<Tetromino> nodePiece(node.piece->clone());
            const int nodeOrientation = node.orientation;
            const int nodeGravityPhase = node.gravityPhase;
            const int nodeLastHorizontalDirection = node.lastHorizontalDirection;
            const int nodePathCost = node.pathCost;
            const std::vector<PlannedAction> nodeActions = node.actions;

            for (const PlannedAction action : possibleActions) {
                if (action == PlannedAction::ROTATE_CW && !nodePiece->canRotate()) {
                    continue;
                }

                std::unique_ptr<Tetromino> nextPiece(nodePiece->clone());
                int nextOrientation = nodeOrientation;
                int nextLastHorizontalDirection = nodeLastHorizontalDirection;
                int nextPathCost = nodePathCost + ACTION_COST;
                bool actionValid = true;
                if (action == PlannedAction::LEFT) {
                    actionValid = board.isValidPosition(*nextPiece, -1, 0);
                    if (actionValid) {
                        nextPiece->move(-1, 0);
                        if (nodeLastHorizontalDirection == 2) {
                            nextPathCost += DIRECTION_CHANGE_PENALTY;
                        }
                        nextLastHorizontalDirection = 1;
                    }
                }
                else if (action == PlannedAction::RIGHT) {
                    actionValid = board.isValidPosition(*nextPiece, 1, 0);
                    if (actionValid) {
                        nextPiece->move(1, 0);
                        if (nodeLastHorizontalDirection == 1) {
                            nextPathCost += DIRECTION_CHANGE_PENALTY;
                        }
                        nextLastHorizontalDirection = 2;
                    }
                }
                else if (action == PlannedAction::ROTATE_CW) {
                    nextPiece->rotateClockwise();
                    actionValid = board.isValidPosition(*nextPiece, 0, 0);
                    if (actionValid) nextOrientation = (nextOrientation + 1) % rotationCount;
                }
                if (!actionValid) {
                    continue;
                }

                std::vector<PlannedAction> nextActions = nodeActions;
                nextActions.push_back(action);
                int nextGravityPhase = nodeGravityPhase;
                bool landed = false;

                for (int loop = 0; loop < AI_ACTION_TICKS; ++loop) {
                    nextGravityPhase++;
                    if (nextGravityPhase >= ticksPerStep) {
                        nextGravityPhase = 0;
                        if (board.isValidPosition(*nextPiece, 0, 1)) {
                            nextPiece->move(0, 1);
                            if (nextPiece->canDrill()
                                && nextPiece->getPoint(0).getY() == BOARD_HEIGHT - 1) {
                                landed = true;
                                break;
                            }
                        }
                        else {
                            landed = true;
                            break;
                        }
                    }
                }

                if (landed) {
                    const int landingX = nextPiece->getPoint(0).getX();
                    const int landingY = nextPiece->getPoint(0).getY();
                    auto existing = std::find_if(candidates.begin(), candidates.end(),
                        [nextOrientation, landingX, landingY](const CandidateMove& candidate) {
                            return candidate.rotations == nextOrientation
                                && candidate.targetX == landingX && candidate.targetY == landingY;
                        });
                    if (existing == candidates.end()) {
                        Board resultingBoard;
                        const double immediateScore = simulateAndScore(board, *nextPiece, resultingBoard);
                        candidates.push_back({ nextOrientation, landingX, landingY,
                            scoreBoard(resultingBoard, immediateScore), nextPathCost,
                            std::move(nextActions) });
                    }
                    else if (nextPathCost < existing->pathCost) {
                        existing->pathCost = nextPathCost;
                        existing->actions = std::move(nextActions);
                    }
                    continue;
                }

                const int x = nextPiece->getPoint(0).getX();
                const int y = nextPiece->getPoint(0).getY();
                int& bestCost = bestCosts[x][y][nextOrientation][nextGravityPhase]
                    [nextLastHorizontalDirection];
                if (nextPathCost >= bestCost) {
                    continue;
                }
                bestCost = nextPathCost;
                nodes.push_back({ std::move(nextPiece), nextOrientation, nextGravityPhase,
                    nextLastHorizontalDirection, nextPathCost, std::move(nextActions) });
                pending.push({ nextPathCost, nodes.size() - 1 });
            }
        }
    }

    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (i == 0 || candidates[i].score > candidates[bestIndex].score
            || (candidates[i].score == candidates[bestIndex].score
                && candidates[i].pathCost < candidates[bestIndex].pathCost)) {
            bestIndex = static_cast<int>(i);
        }
    }

    if (candidates.empty()) {
        plannedActions.clear();
        nextPlannedAction = 0;
        return;
    }

    int chosenIndex = bestIndex;
    const bool isSpecial = currentPiece->canDrill() || currentPiece->clearsRowOnLock();
    const int candidateCount = static_cast<int>(candidates.size());

    if (difficulty == Difficulty::NOVICE && isSpecial) {
        chosenIndex = std::rand() % candidateCount;
    }
    else {
        int mistakeOneIn = 0;
        if (difficulty == Difficulty::GOOD) {
            mistakeOneIn = GOOD_MISTAKE_ONE_IN;
        }
        else if (difficulty == Difficulty::NOVICE) {
            mistakeOneIn = NOVICE_MISTAKE_ONE_IN;
        }

        if (mistakeOneIn > 0 && candidateCount > 1 && (std::rand() % mistakeOneIn == 0)) {
            int randIdx = std::rand() % candidateCount;
            chosenIndex = (randIdx == bestIndex) ? (randIdx + 1) % candidateCount : randIdx;
        }
    }

    plannedActions = std::move(candidates[chosenIndex].actions);
    nextPlannedAction = 0;
} 

// Executes the next planned action without recalculating the route on each gravity tick.
int ComputerPlayer::performTickAction(int gravityTickCounter, int ticksPerStep) {
    if (gameOver || currentPiece == nullptr || currentPiece->isDrilling()) {
        return 0;
    }

    if (ticksPerStep <= 0 || ticksPerStep > TICKS_PER_STEP) {
        ticksPerStep = TICKS_PER_STEP;
    }

    actionTickCounter++;
    if (actionTickCounter < AI_ACTION_TICKS) {
        return 0;
    }
    actionTickCounter = 0;

    if (hasPlannedMove && (plannedTicksPerStep != ticksPerStep
        || plannedGravityPhase != gravityTickCounter)) {
        resetMovePlan();
    }

    if (!hasPlannedMove) {
        chooseMove(gravityTickCounter, ticksPerStep);
        hasPlannedMove = true;
    }

    if (nextPlannedAction < plannedActions.size()) {
        const PlannedAction action = plannedActions[nextPlannedAction];
        bool actionSucceeded = true;
        if (action == PlannedAction::LEFT) {
            actionSucceeded = board.isValidPosition(*currentPiece, -1, 0);
            if (actionSucceeded) executeAction(MoveAction::LEFT);
        }
        else if (action == PlannedAction::RIGHT) {
            actionSucceeded = board.isValidPosition(*currentPiece, 1, 0);
            if (actionSucceeded) executeAction(MoveAction::RIGHT);
        }
        else if (action == PlannedAction::ROTATE_CW) {
            executeAction(MoveAction::ROTATE_CW, &actionSucceeded);
        }

        if (!actionSucceeded) {
            resetMovePlan();
            return 0;
        }
        nextPlannedAction++;
        plannedGravityPhase = (gravityTickCounter + AI_ACTION_TICKS) % ticksPerStep;
        return 0;
    }

    plannedGravityPhase = (gravityTickCounter + AI_ACTION_TICKS) % ticksPerStep;
    return 0;
}
