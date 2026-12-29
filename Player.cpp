#include "Player.h"
#include "io_utils.h"
#include <iostream>

// Converts uppercase ASCII letters to lowercase safely (avoids UB on negative char values).
static char toLowerChar(char ch) {
    if (ch >= 'A' && ch <= 'Z') {
        return ch - 'A' + 'a';
    }
    return ch;
}

// Updates only cells changed by a move or rotation to avoid briefly erasing the whole piece.
static void drawPieceTransition(const Tetromino& oldPiece, const Tetromino& newPiece,
    int boardLeftX, int boardTopY, bool useColor) {
    if (isSilentMode()) return;
    if (useColor) {
        setTextColor(newPiece.getColor());
    }

    for (int i = 0; i < oldPiece.getBlockCount(); ++i) {
        const Point& oldPoint = oldPiece.getPoint(i);
        bool remainsOccupied = false;
        for (int j = 0; j < newPiece.getBlockCount(); ++j) {
            const Point& newPoint = newPiece.getPoint(j);
            if (oldPoint.getX() == newPoint.getX() && oldPoint.getY() == newPoint.getY()) {
                remainsOccupied = true;
                break;
            }
        }
        if (!remainsOccupied) {
            Point screenPoint(boardLeftX + oldPoint.getX(), boardTopY + oldPoint.getY(), ' ');
            screenPoint.draw();
        }
    }

    for (int i = 0; i < newPiece.getBlockCount(); ++i) {
        const Point& newPoint = newPiece.getPoint(i);
        bool wasOccupied = false;
        for (int j = 0; j < oldPiece.getBlockCount(); ++j) {
            const Point& oldPoint = oldPiece.getPoint(j);
            if (newPoint.getX() == oldPoint.getX() && newPoint.getY() == oldPoint.getY()) {
                wasOccupied = true;
                break;
            }
        }
        if (!wasOccupied) {
            Point screenPoint(boardLeftX + newPoint.getX(), boardTopY + newPoint.getY(), newPoint.getChar());
            screenPoint.draw();
        }
    }

    if (useColor) {
        resetTextColor();
    }
}

// Base constructor for derived players without keyboard controls (e.g., AI).
Player::Player(int boardX, int boardY, PieceSequence& seq, const char* playerLabel)
    : board(), currentPiece(nullptr), gameOver(false),
    boardLeftX(boardX), boardTopY(boardY), score(0), linesClearedCount(0), colorMode(true),
    keys{}, sequence(seq), currentPieceIndex(0), nextPiece(nullptr),
    label(playerLabel != nullptr ? playerLabel : "PLAYER"),
    statusMessage(), statusColor(COLOR_DEFAULT), statusTicksLeft(0),
    recorder(nullptr), recordAsPlayerA(true), currentCyclePtr(nullptr) {}

// Stores board screen coordinates, normalized lowercase key bindings, and shared piece sequence.
Player::Player(int boardX, int boardY, const char playerKeys[NUM_KEYS], PieceSequence& seq,
    const char* playerLabel)
    : Player(boardX, boardY, seq, playerLabel) {
    for (int i = 0; i < NUM_KEYS; ++i) {
        keys[i] = toLowerChar(playerKeys[i]);
    }
}
Player::~Player() {
    delete currentPiece;
    delete nextPiece;
    currentPiece = nullptr;
    nextPiece = nullptr;
}

void Player::setRecorder(ReplayManager* rec, bool isPlayerA, const int* cyclePtr) {
    recorder = rec;
    recordAsPlayerA = isPlayerA;
    currentCyclePtr = cyclePtr;
}

// Resets all player state for a new game and loads the first two pieces from the sequence.
void Player::init() {
    score = 0;
    linesClearedCount = 0;
    gameOver = false;
    currentPieceIndex = 0;
    statusMessage.clear();
    statusColor = COLOR_DEFAULT;
    statusTicksLeft = 0;
    board.clear();

    delete currentPiece;
    delete nextPiece;
    SpawnedPiece first = sequence.getPieceEntryAt(currentPieceIndex);
    SpawnedPiece second = sequence.getPieceEntryAt(currentPieceIndex + 1);
    currentPiece = createTetromino(first.type, first.spawnX, SPAWN_Y);
    nextPiece = createTetromino(second.type, 0, 0);
}

TetrominoType Player::getNextPieceType() {
    return sequence.getPieceAt(currentPieceIndex + 1);
}

// Promotes nextPiece from its preview origin (0, 0) to the spawn point and draws the next preview piece.
void Player::spawnNewPiece() {
    currentPieceIndex++;

    int previewX = boardLeftX + PREVIEW_OFFSET_X;
    int previewY = boardTopY + PREVIEW_OFFSET_Y;

    nextPiece->erase(previewX, previewY);

    SpawnedPiece spawned = sequence.getPieceEntryAt(currentPieceIndex);
    SpawnedPiece upcoming = sequence.getPieceEntryAt(currentPieceIndex + 1);

    delete currentPiece;
    currentPiece = nextPiece;
    currentPiece->move(spawned.spawnX, SPAWN_Y);

    nextPiece = createTetromino(upcoming.type, 0, 0);
    nextPiece->draw(previewX, previewY, colorMode);

    // If the newly spawned piece immediately collides, this player loses.
    if (!board.isValidPosition(*currentPiece, 0, 0)) {
        gameOver = true;
    }
    else {
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }
}

// Moves the active piece and redraws only the cells whose occupancy changed.
void Player::tryMove(int dx, int dy) {
    if (board.isValidPosition(*currentPiece, dx, dy)) {
        Tetromino* movedPiece = currentPiece->clone();
        movedPiece->move(dx, dy);
        drawPieceTransition(*currentPiece, *movedPiece, boardLeftX, boardTopY, colorMode);
        delete currentPiece;
        currentPiece = movedPiece;
    }
}

// Tests rotation on a polymorphic clone and commits it only if the rotated blocks fit.
bool Player::tryRotate(bool clockwise) {
    if (!currentPiece->canRotate()) {
        return false;
    }

    Tetromino* temp = currentPiece->clone();
    if (clockwise) {
        temp->rotateClockwise();
    }
    else {
        temp->rotateCounterClockwise();
    }

    if (board.isValidPosition(*temp, 0, 0)) {
        drawPieceTransition(*currentPiece, *temp, boardLeftX, boardTopY, colorMode);
        delete currentPiece;
        currentPiece = temp;
        return true;
    }
    else {
        delete temp;
        return false;
    }
}

// Drops the active piece as far down as possible, awards hard-drop points, and locks it.
int Player::executeHardDrop() {
    if (currentPiece->isDrilling()) {
        return 0;
    }

    int dropDistance = 0;
    while (board.isValidPosition(*currentPiece, 0, dropDistance + 1)) {
        dropDistance++;
    }

    if (dropDistance > 0) {
        currentPiece->erase(boardLeftX, boardTopY);
        currentPiece->move(0, dropDistance);
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }

    score += SCORE_HARD_DROP;
    updateScoreDisplay();

    if (currentPiece->canDrill()) {
        int y = currentPiece->getPoint(0).getY();
        if (y >= BOARD_HEIGHT - 1) {
            currentPiece->erase(boardLeftX, boardTopY);
            spawnNewPiece();
        }
        else {
            currentPiece->startDrilling();
        }
        return 0;
    }

    return lockAndProcessLines();
}

// Executes a single player action (recording it first when a recorder is attached).
int Player::executeAction(MoveAction action, bool* succeeded) {
    if (succeeded != nullptr) {
        *succeeded = true;
    }

    if (gameOver || currentPiece == nullptr) {
        if (succeeded != nullptr) {
            *succeeded = false;
        }
        return 0;
    }

    if (recorder != nullptr && currentCyclePtr != nullptr) {
        recorder->recordMove(recordAsPlayerA, *currentCyclePtr, action);
    }

    switch (action) {
    case MoveAction::LEFT:
        if (currentPiece->canMoveSideways()) {
            tryMove(-1, 0);
        }
        return 0;
    case MoveAction::RIGHT:
        if (currentPiece->canMoveSideways()) {
            tryMove(1, 0);
        }
        return 0;
    case MoveAction::ROTATE_CW: {
        bool rotated = tryRotate(true);
        if (succeeded != nullptr) {
            *succeeded = rotated;
        }
        return 0;
    }
    case MoveAction::ROTATE_CCW: {
        bool rotated = tryRotate(false);
        if (succeeded != nullptr) {
            *succeeded = rotated;
        }
        return 0;
    }
    case MoveAction::SOFT_DROP:
        if (currentPiece->isDrilling()) {
            return 0;
        }
        // Check row +1 first so soft drop cannot jump through a 1-row obstacle into row +2.
        if (board.isValidPosition(*currentPiece, 0, 1)) {
            if (board.isValidPosition(*currentPiece, 0, 2)) {
                tryMove(0, 2);
            }
            else {
                tryMove(0, 1);
            }
        }
        return 0;
    case MoveAction::HARD_DROP:
        return executeHardDrop();
    }

    return 0;
}

// Processes a keypress if it matches one of this player's controls.
bool Player::handleKeyPress(char inputKey, int* linesClearedOut) {
    if (linesClearedOut != nullptr) {
        *linesClearedOut = 0;
    }

    if (gameOver || currentPiece == nullptr) return false;

    char k = toLowerChar(inputKey);
    MoveAction action = MoveAction::LEFT;

    if (k == keys[KEY_LEFT]) {
        action = MoveAction::LEFT;
    }
    else if (k == keys[KEY_RIGHT]) {
        action = MoveAction::RIGHT;
    }
    else if (k == keys[KEY_ROTATE_CW]) {
        action = MoveAction::ROTATE_CW;
    }
    else if (k == keys[KEY_ROTATE_CCW]) {
        action = MoveAction::ROTATE_CCW;
    }
    else if (k == keys[KEY_DROP]) {
        action = MoveAction::SOFT_DROP;
    }
    else if (k == keys[KEY_HARD_DROP]) {
        action = MoveAction::HARD_DROP;
    }
    else {
        return false;
    }

    int cleared = executeAction(action);
    if (linesClearedOut != nullptr) {
        *linesClearedOut = cleared;
    }
    return true;
}

// Handles one gravity step for a DrillPiece.
void Player::handleDrillStep() {
    const Point& p = currentPiece->getPoint(0);
    int x = p.getX();
    int y = p.getY();

    // Case 1: Reached the bottom row of the board -> disappear without locking.
    if (y >= BOARD_HEIGHT - 1) {
        currentPiece->erase(boardLeftX, boardTopY);
        spawnNewPiece();
        return;
    }

    // Case 2: Cell directly below is empty -> keep falling normally.
    if (board.isValidPosition(*currentPiece, 0, 1)) {
        tryMove(0, 1);
        return;
    }

    // Case 3: Occupied block directly below -> lock sideways control, flash impact, destroy block, and descend.
    currentPiece->startDrilling();
    currentPiece->erase(boardLeftX, boardTopY);

    if (!isSilentMode()) {
        gotoxy(boardLeftX + x, boardTopY + y + 1);
        if (colorMode) {
            setTextColor(COLOR_O);
        }
        std::cout << 'X' << std::flush;
        sleepMs(120);
        if (colorMode) {
            resetTextColor();
        }
    }

    board.clearCell(y + 1, x);
    currentPiece->move(0, 1);
    currentPiece->draw(boardLeftX, boardTopY, colorMode);
}

// Moves the active piece down by 1 row, or locks it if it has landed.
int Player::updateStep() {
    if (gameOver || currentPiece == nullptr) return 0;

    if (currentPiece->canDrill()) {
        handleDrillStep();
        return 0;
    }

    if (board.isValidPosition(*currentPiece, 0, 1)) {
        tryMove(0, 1);
        return 0;
    }

    return lockAndProcessLines();
}

// Commits the piece to the board, clears completed rows, updates score, and spawns the next piece.
int Player::lockAndProcessLines() {
    if (currentPiece->clearsRowOnLock()) {
        int row = currentPiece->getPoint(0).getY();
        currentPiece->erase(boardLeftX, boardTopY);

        if (!isSilentMode()) {
            // Flash a horizontal laser beam across the target row before clearing it.
            gotoxy(boardLeftX, boardTopY + row);
            if (colorMode) {
                setTextColor(COLOR_LASER);
            }
            for (int c = 0; c < BOARD_WIDTH; ++c) {
                std::cout << '=';
            }
            std::cout.flush();
            sleepMs(80);
            if (colorMode) {
                resetTextColor();
            }
        }

        board.clearRow(row);
        linesClearedCount++;
        score += SCORE_SINGLE;
        updateScoreDisplay();
        board.draw(boardLeftX, boardTopY, colorMode);
        spawnNewPiece();
        return 0; // Laser awards points without sending garbage lines.
    }

    board.lockPiece(*currentPiece);

    int cleared = board.clearFullLines();
    linesClearedCount += cleared;

    switch (cleared) {
    case 1: score += SCORE_SINGLE; break;
    case 2: score += SCORE_DOUBLE; break;
    case 3: score += SCORE_TRIPLE; break;
    case 4: score += SCORE_TETRIS; break;
    default: break;
    }

    if (cleared > 0) {
        updateScoreDisplay();
        board.draw(boardLeftX, boardTopY, colorMode);
    }

    spawnNewPiece();

    return cleared;
}

// Shared post-processing after garbage lines are added to the board.
void Player::finishGarbageReceive(bool survived) {
    if (!survived) {
        gameOver = true;
    }
    else {
        // Lift the active piece upward if rising garbage now overlaps it.
        while (!board.isValidPosition(*currentPiece, 0, 0)) {
            bool atTop = false;
            for (int i = 0; i < currentPiece->getBlockCount(); ++i) {
                if (currentPiece->getPoint(i).getY() <= 0) {
                    atTop = true;
                    break;
                }
            }
            if (atTop) {
                gameOver = true;
                break;
            }
            currentPiece->moveUp();
        }
    }

    board.draw(boardLeftX, boardTopY, colorMode);
    if (!gameOver && currentPiece != nullptr) {
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }
}

// Adds garbage rows to the bottom of the board and lifts the falling piece if needed to avoid overlap.
void Player::receiveGarbageLines(int count) {
    if (gameOver || count <= 0) return;

    finishGarbageReceive(board.addGarbageLines(count));
}

// Adds garbage rows with explicit gap columns (used in -save and -load modes).
void Player::receiveGarbageLines(int count, int hole1, int hole2) {
    if (gameOver || count <= 0) return;

    finishGarbageReceive(board.addGarbageLines(count, hole1, hole2));
}

// Draws the bordered info panel frame, player title, and "NEXT:" header.
void Player::drawInfoPanel() const {
    if (isSilentMode()) return;
    int panelX = boardLeftX + PANEL_OFFSET_X;

    if (colorMode) {
        resetTextColor();
    }

    for (int row = 0; row < PANEL_HEIGHT; ++row) {
        gotoxy(panelX, boardTopY + row);
        if (row == 0 || row == 2 || row == 5 || row == PANEL_HEIGHT - 1) {
            std::cout << '+';
            for (int i = 0; i < PANEL_INNER_WIDTH; ++i) {
                std::cout << '-';
            }
            std::cout << '+';
        }
        else {
            std::cout << '|';
            for (int i = 0; i < PANEL_INNER_WIDTH; ++i) {
                std::cout << ' ';
            }
            std::cout << '|';
        }
    }

    gotoxy(panelX + 2, boardTopY + 1);
    std::cout << label;

    gotoxy(panelX + 2, boardTopY + 6);
    std::cout << "NEXT:";
}

// Renders the complete player UI: borders, board, side info panel, NEXT preview, and falling piece.
void Player::drawFull() {
    if (isSilentMode()) return;
    board.drawBorders(boardLeftX, boardTopY);
    board.draw(boardLeftX, boardTopY, colorMode);
    drawInfoPanel();
    updateScoreDisplay();

    if (nextPiece != nullptr) {
        nextPiece->draw(boardLeftX + PREVIEW_OFFSET_X, boardTopY + PREVIEW_OFFSET_Y, colorMode);
    }

    if (!gameOver && currentPiece != nullptr) {
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }

    if (statusTicksLeft > 0) {
        drawStatusAlert();
    }
}

// Renders the active status alert padded/clipped to 16 characters below the side info panel.
void Player::drawStatusAlert() const {
    if (isSilentMode()) return;
    static constexpr std::size_t ALERT_WIDTH = 16;
    int alertX = boardLeftX + PANEL_OFFSET_X;
    int alertY = boardTopY + PANEL_HEIGHT + 1;

    gotoxy(alertX, alertY);
    if (colorMode) {
        setTextColor(statusColor);
    }

    if (statusMessage.size() >= ALERT_WIDTH) {
        std::cout << statusMessage.substr(0, ALERT_WIDTH);
    }
    else {
        std::cout << statusMessage << std::string(ALERT_WIDTH - statusMessage.size(), ' ');
    }

    if (colorMode) {
        resetTextColor();
    }
}

// Stores and immediately draws a temporary status alert below the side info panel.
void Player::showStatusAlert(const std::string& message, int color, int durationTicks) {
    statusMessage = message;
    statusColor = color;
    statusTicksLeft = durationTicks;

    if (statusTicksLeft > 0) {
        drawStatusAlert();
    }
}

// Decrements the active alert timer and clears the alert line when it reaches 0.
void Player::tickStatusAlert() {
    if (statusTicksLeft <= 0) {
        return;
    }

    statusTicksLeft--;
    if (statusTicksLeft == 0) {
        statusMessage.clear();
        statusColor = COLOR_DEFAULT;

        if (!isSilentMode()) {
            gotoxy(boardLeftX + PANEL_OFFSET_X, boardTopY + PANEL_HEIGHT + 1);
            if (colorMode) {
                resetTextColor();
            }
            std::cout << "                ";
        }
    }
}

// Prints the player's current score and line count inside the side info panel.
void Player::updateScoreDisplay() {
    if (isSilentMode()) return;
    int panelX = boardLeftX + PANEL_OFFSET_X;

    if (colorMode) {
        resetTextColor();
    }

    gotoxy(panelX + 2, boardTopY + 3);
    std::cout << "Score: " << score;

    gotoxy(panelX + 2, boardTopY + 4);
    std::cout << "Lines: " << linesClearedCount;
}