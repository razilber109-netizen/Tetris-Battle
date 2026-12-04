#include "Player.h"
#include "io_utils.h"
#include <cctype>
#include <iostream>

Player::Player(int boardX, int boardY, const char playerKeys[NUM_KEYS], PieceSequence& seq)
    : boardLeftX(boardX), boardTopY(boardY), score(0), linesClearedCount(0), gameOver(false), colorMode(true),
    sequence(seq), currentPieceIndex(0), board() {
    for (int i = 0; i < NUM_KEYS; ++i) {
        keys[i] = (char)tolower(playerKeys[i]);
    }
}

void Player::init() {
    score = 0;
    linesClearedCount = 0;
    gameOver = false;
    currentPieceIndex = 0;
    board.clear();

    currentPiece = Tetromino(sequence.getPieceAt(currentPieceIndex), 4, 0);
    nextPiece = Tetromino(sequence.getPieceAt(currentPieceIndex + 1), 12, 2);
}

void Player::spawnNewPiece() {
    currentPieceIndex++;

    nextPiece.erase(boardLeftX, boardTopY);

    currentPiece = nextPiece;
    currentPiece.move(-8, -2);

    nextPiece = Tetromino(sequence.getPieceAt(currentPieceIndex + 1), 12, 2);
    nextPiece.draw(boardLeftX, boardTopY, colorMode);

    if (!board.isValidPosition(currentPiece, 0, 0)) {
        gameOver = true;
    } else {
        currentPiece.draw(boardLeftX, boardTopY, colorMode);
    }
}

void Player::tryMove(int dx, int dy) {
    if (board.isValidPosition(currentPiece, dx, dy)) {
        currentPiece.erase(boardLeftX, boardTopY);
        currentPiece.move(dx, dy);
        currentPiece.draw(boardLeftX, boardTopY, colorMode);
    }
}

void Player::tryRotate(bool clockwise) {
    // Validate the rotated copy before replacing the current piece.
    Tetromino temp = currentPiece;
    if (clockwise) {
        temp.rotateClockwise();
    }
    else {
        temp.rotateCounterClockwise();
    }

    if (board.isValidPosition(temp, 0, 0)) {
        currentPiece.erase(boardLeftX, boardTopY);
        currentPiece = temp;
        currentPiece.draw(boardLeftX, boardTopY, colorMode);
    }
}

int Player::executeHardDrop() {
    int dropDistance = 0;
    while (board.isValidPosition(currentPiece, 0, dropDistance + 1)) {
        dropDistance++;
    }

    if (dropDistance > 0) {
        currentPiece.erase(boardLeftX, boardTopY);
        currentPiece.move(0, dropDistance);
        currentPiece.draw(boardLeftX, boardTopY, colorMode);
    }

    score += GameConfig::SCORE_HARD_DROP;
    updateScoreDisplay();

    return lockAndProcessLines();
}

bool Player::handleKeyPress(char inputKey) {
    if (gameOver) return false;

    char k = (char)tolower(inputKey);

    if (k == keys[KEY_LEFT]) {
        tryMove(-1, 0);
        return true;
    }
    if (k == keys[KEY_RIGHT]) {
        tryMove(1, 0);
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
        if (board.isValidPosition(currentPiece, 0, 2)) {
            tryMove(0, 2);
        }
        else if (board.isValidPosition(currentPiece, 0, 1)) {
            tryMove(0, 1);
        }
        return true;
    }
    if (k == keys[KEY_HARD_DROP]) {
        executeHardDrop();
        return true;
    }

    return false;
}

int Player::updateStep() {
    if (gameOver) return 0;

    if (board.isValidPosition(currentPiece, 0, 1)) {
        tryMove(0, 1);
        return 0;
    }

    return lockAndProcessLines();
}

int Player::lockAndProcessLines() {
    board.lockPiece(currentPiece);

    int cleared = board.clearFullLines();
    linesClearedCount += cleared;

    switch (cleared) {
    case 1: score += GameConfig::SCORE_SINGLE; break;
    case 2: score += GameConfig::SCORE_DOUBLE; break;
    case 3: score += GameConfig::SCORE_TRIPLE; break;
    case 4: score += GameConfig::SCORE_TETRIS; break;
    default: break;
    }

    if (cleared > 0) {
        updateScoreDisplay();
        board.draw(boardLeftX, boardTopY, colorMode);
    }

    spawnNewPiece();

    return cleared;
}

void Player::receiveGarbageLines(int count) {
    if (gameOver || count <= 0) return;

    bool survived = board.addGarbageLines(count);
    if (!survived) {
        gameOver = true;
    }

    board.draw(boardLeftX, boardTopY, colorMode);
    if (!gameOver) {
        currentPiece.draw(boardLeftX, boardTopY, colorMode);
    }
}

void Player::drawFull() const {
    board.drawBorders(boardLeftX, boardTopY);
    board.draw(boardLeftX, boardTopY, colorMode);
    updateScoreDisplay();

    gotoxy(boardLeftX + 12, boardTopY + 1);
    std::cout << "NEXT:";
    nextPiece.draw(boardLeftX, boardTopY, colorMode);

    if (!gameOver) {
        currentPiece.draw(boardLeftX, boardTopY, colorMode);
    }
}

void Player::updateScoreDisplay() const {
    gotoxy(boardLeftX, boardTopY - 1);
    std::cout << "Score: " << score << " | Lines: " << linesClearedCount << "   ";
}