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

// Allocates the matching Tetromino subclass for a given piece type.
static Tetromino* createPiece(TetrominoType type, int startX, int startY) {
    switch (type) {
    case TetrominoType::DRILL:
        return new DrillPiece(startX, startY);
    case TetrominoType::LASER:
        return new LaserPiece(startX, startY);
    default:
        return new Tetromino(type, startX, startY);
    }
}

// Stores board screen coordinates, normalized lowercase key bindings, and shared piece sequence.
Player::Player(int boardX, int boardY, const char playerKeys[NUM_KEYS], PieceSequence& seq)
    : boardLeftX(boardX), boardTopY(boardY), score(0), linesClearedCount(0), gameOver(false), colorMode(true),
    sequence(seq), currentPieceIndex(0), board(), currentPiece(nullptr), nextPiece(nullptr) {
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

// Resets all player state for a new game and loads the first two pieces from the sequence.
void Player::init() {
    score = 0;
    linesClearedCount = 0;
    gameOver = false;
    currentPieceIndex = 0;
    board.clear();

    delete currentPiece;
    delete nextPiece;
    currentPiece = createPiece(sequence.getPieceAt(currentPieceIndex), 4, 0);
    nextPiece = createPiece(sequence.getPieceAt(currentPieceIndex + 1), 12, 2);
}

// Moves the preview piece from (12, 2) to the spawn point (4, 0) and draws the next preview piece.
void Player::spawnNewPiece() {
    currentPieceIndex++;

    nextPiece->erase(boardLeftX, boardTopY);

    delete currentPiece;
    currentPiece = nextPiece;
    currentPiece->move(-8, -2); // Translate from NEXT preview offset (12, 2) to spawn (4, 0).

    nextPiece = createPiece(sequence.getPieceAt(currentPieceIndex + 1), 12, 2);
    nextPiece->draw(boardLeftX, boardTopY, colorMode);

    // If the newly spawned piece immediately collides, this player loses.
    if (!board.isValidPosition(*currentPiece, 0, 0)) {
        gameOver = true;
    }
    else {
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }
}

// Moves and redraws the active piece only if the target offset is collision-free.
void Player::tryMove(int dx, int dy) {
    if (board.isValidPosition(*currentPiece, dx, dy)) {
        currentPiece->erase(boardLeftX, boardTopY);
        currentPiece->move(dx, dy);
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }
}

// Tests rotation on a polymorphic clone and commits it only if the rotated blocks fit.
void Player::tryRotate(bool clockwise) {
    Tetromino* temp = currentPiece->clone();
    if (clockwise) {
        temp->rotateClockwise();
    }
    else {
        temp->rotateCounterClockwise();
    }

    if (board.isValidPosition(*temp, 0, 0)) {
        currentPiece->erase(boardLeftX, boardTopY);
        delete currentPiece;
        currentPiece = temp;
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }
    else {
        delete temp;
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

// Processes a keypress if it matches one of this player's controls.
bool Player::handleKeyPress(char inputKey, int* linesClearedOut) {
    if (linesClearedOut != nullptr) {
        *linesClearedOut = 0;
    }

    if (gameOver || currentPiece == nullptr) return false;

    char k = toLowerChar(inputKey);

    if (k == keys[KEY_LEFT]) {
        if (currentPiece->canMoveSideways()) {
            tryMove(-1, 0);
        }
        return true;
    }
    if (k == keys[KEY_RIGHT]) {
        if (currentPiece->canMoveSideways()) {
            tryMove(1, 0);
        }
        return true;
    }
    if (k == keys[KEY_ROTATE_CW]) {
        tryRotate(true);
        return true;
    }
    if (k == keys[KEY_ROTATE_CCW]) {
        tryRotate(false);
        return true;
    }
    if (k == keys[KEY_DROP]) {
        if (currentPiece->isDrilling()) {
            return true;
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
        return true;
    }
    if (k == keys[KEY_HARD_DROP]) {
        int cleared = executeHardDrop();
        if (linesClearedOut != nullptr) {
            *linesClearedOut = cleared;
        }
        return true;
    }

    return false;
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

    // Case 3: Occupied block directly below -> lock sideways control, destroy that block, and descend.
    currentPiece->startDrilling();
    currentPiece->erase(boardLeftX, boardTopY);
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

// Adds garbage rows to the bottom of the board and lifts the falling piece if needed to avoid overlap.
void Player::receiveGarbageLines(int count) {
    if (gameOver || count <= 0) return;

    bool survived = board.addGarbageLines(count);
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

// Renders the complete player UI: borders, board, score header, NEXT preview, and falling piece.
void Player::drawFull() {
    board.drawBorders(boardLeftX, boardTopY);
    board.draw(boardLeftX, boardTopY, colorMode);
    updateScoreDisplay();

    gotoxy(boardLeftX + 12, boardTopY + 1);
    std::cout << "NEXT:";
    if (nextPiece != nullptr) {
        nextPiece->draw(boardLeftX, boardTopY, colorMode);
    }

    if (!gameOver && currentPiece != nullptr) {
        currentPiece->draw(boardLeftX, boardTopY, colorMode);
    }
}

// Prints the player's current score and line count on the row directly above the board.
void Player::updateScoreDisplay() {
    gotoxy(boardLeftX, boardTopY - 1);
    std::cout << "Score: " << score << " | Lines: " << linesClearedCount << "   ";
}