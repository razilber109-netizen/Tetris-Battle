#include "GameManager.h"
#include "io_utils.h"
#include <iostream>
#include <conio.h>   
#include <windows.h>                                                  

// Default key bindings for Player 1 (left board) and Player 2 (right board):
// { LEFT, RIGHT, ROTATE_CW, ROTATE_CCW, DROP, HARD_DROP }.
static const char P1_KEYS[NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
static const char P2_KEYS[NUM_KEYS] = { 'j', 'l', 'i', 'u', 'k', 'm' };

// Reads a key from console input, discarding two-byte extended keys (arrows, F-keys).
static int readKey() {
    int ch = _getch();
    if (ch == 0 || ch == 0xE0) {
        _getch();
        return -1;
    }
    return ch;
}

// Initializes both players with their screen positions, controls, and the shared piece sequence.
GameManager::GameManager()
    : pieceSequence(),
    player1(PLAYER1_X, BOARDS_Y, P1_KEYS, pieceSequence),
    player2(PLAYER2_X, BOARDS_Y, P2_KEYS, pieceSequence),
    isGamePaused(false),
    isColorMode(true) {
}

// Returns how many garbage lines to send to the opponent based on lines cleared simultaneously.
int GameManager::calculateGarbage(int linesCleared) {
    switch (linesCleared) {
    case 2: return GARBAGE_DOUBLE;
    case 3: return GARBAGE_TRIPLE;
    case 4: return GARBAGE_TETRIS;
    }

    return GARBAGE_SINGLE;
}

// Displays the main menu in a loop and dispatches the user's selected option.
void GameManager::run() {
    hideCursor();

    char choice = 0;
    while (choice != '9') {
        clear_screen();
        showMenu();

        int rawKey = readKey();
        if (rawKey < 0) {
            continue;
        }
        choice = (char)rawKey;

        switch (choice) {
        case '1':
            startNewGame();
            break;
        case '2':
            if (isGamePaused) {
                resumeGame();
            }
            break;
        case '3':

            isColorMode = !isColorMode;
            break;
        case '8':
            showInstructions();
            break;
        case '9':
            break;
        default:
            break;
        }
    }

    clear_screen();
    gotoxy(0, 0);
    std::cout << "Exiting game. Goodbye!\n";
}

// Renders the main menu options (showing Continue only when a match is paused).
void GameManager::showMenu() {
    gotoxy(25, 5);
    std::cout << "=============================";
    gotoxy(25, 6);
    std::cout << "    TETRIS BATTLE - MENU     ";
    gotoxy(25, 7);
    std::cout << "=============================";

    gotoxy(25, 9);
    std::cout << "(1) Start a new game";

    if (isGamePaused) {
        gotoxy(25, 10);
        std::cout << "(2) Continue paused game";
    }

    gotoxy(25, 11);
    std::cout << "(3) Toggle Color Mode [Current: "
        << (isColorMode ? "ON" : "OFF") << "]";

    gotoxy(25, 12);
    std::cout << "(8) Present instructions and keys";

    gotoxy(25, 13);
    std::cout << "(9) EXIT";

    gotoxy(25, 15);
    std::cout << "Please select an option: ";
}

// Displays the controls for both players and waits for any key to return to the menu.
void GameManager::showInstructions() {
    clear_screen();
    gotoxy(10, 2);
    std::cout << "--- GAME INSTRUCTIONS & KEYS ---";

    gotoxy(10, 5);
    std::cout << "Player 1 (Left):";
    gotoxy(10, 6);
    std::cout << "A/a: Left | D/d: Right | W/w: Rotate CW | Q/q: Rotate CCW";
    gotoxy(10, 7);
    std::cout << "S/s: Drop (2 rows) | X/x: Hard Drop";

    gotoxy(10, 10);
    std::cout << "Player 2 (Right):";
    gotoxy(10, 11);
    std::cout << "J/j: Left | L/l: Right | I/i: Rotate CW | U/u: Rotate CCW";
    gotoxy(10, 12);
    std::cout << "K/k: Drop (2 rows) | M/m: Hard Drop";

    gotoxy(10, 15);
    std::cout << "General: ESC pauses the game and returns to the menu.";
    gotoxy(10, 17);
    std::cout << "Press any key to return to menu...";

    readKey();
}

// Resets the shared piece sequence and both players, redraws the screen, and enters the game loop.
void GameManager::startNewGame() {
    isGamePaused = false;

    pieceSequence.reset(); 
    player1.setColorMode(isColorMode);
    player2.setColorMode(isColorMode);
    player1.init();
    player2.init();

    clear_screen();

    player1.drawFull();
    player2.drawFull();

    gameLoop();
}

// Applies any updated color setting, redraws both boards, and continues the paused match.
void GameManager::resumeGame() {
    player1.setColorMode(isColorMode);
    player2.setColorMode(isColorMode);

    clear_screen();

    player1.drawFull();
    player2.drawFull();

    gameLoop();
}

// Determines the winner if one or both players topped out (breaking simultaneous ties by score).
bool GameManager::handleGameOverIfNeeded() {
    bool p1Lost = player1.isGameOver();
    bool p2Lost = player2.isGameOver();

    if (!p1Lost && !p2Lost) {
        return false;
    }

    isGamePaused = false;

    int winner = 0;
    if (p1Lost && !p2Lost) {
        winner = 2;
    }
    else if (p2Lost && !p1Lost) {
        winner = 1;
    }
    else {
        // Both players lost on the same step: higher score wins, equal score is a tie.
        if (player1.getScore() > player2.getScore()) {
            winner = 1;
        }
        else if (player2.getScore() > player1.getScore()) {
            winner = 2;
        }
        else {
            winner = 0;
        }
    }

    showGameOverBanner(winner);
    return true;
}

// Runs the real-time match loop: drains pending keypresses each tick and applies periodic gravity.
void GameManager::gameLoop() {
    int tickCounter = 0;

    while (true) {
        // Process all buffered keyboard inputs so both players stay responsive.
        while (_kbhit()) {
            int rawKey = readKey();
            if (rawKey < 0) {
                continue;
            }
            char key = (char)rawKey;

            // ESC pauses the match and returns to the main menu.
            if (key == 27) {
                isGamePaused = true;
                return;
            }

            int p1Cleared = 0;
            int p2Cleared = 0;
            if (!player1.handleKeyPress(key, &p1Cleared)) {
                player2.handleKeyPress(key, &p2Cleared);
            }

            // Send garbage immediately when a hard drop clears 2 or more lines.
            if (p1Cleared >= 2) {
                int garbage = calculateGarbage(p1Cleared);
                player2.receiveGarbageLines(garbage);
            }
            if (p2Cleared >= 2) {
                int garbage = calculateGarbage(p2Cleared);
                player1.receiveGarbageLines(garbage);
            }

            if (handleGameOverIfNeeded()) {
                return;
            }
        }

        // Advance gravity once every TICKS_PER_STEP sleep intervals.
        tickCounter++;
        if (tickCounter >= TICKS_PER_STEP) {
            tickCounter = 0;

            int p1Cleared = player1.updateStep();
            int p2Cleared = player2.updateStep();

            if (p1Cleared >= 2) {
                int garbage = calculateGarbage(p1Cleared);
                player2.receiveGarbageLines(garbage);
            }
            if (p2Cleared >= 2) {
                int garbage = calculateGarbage(p2Cleared);
                player1.receiveGarbageLines(garbage);
            }

            if (handleGameOverIfNeeded()) {
                return;
            }
        }

        Sleep(SLEEP_MS);
    }
}

// Displays the winner banner centered between both boards and waits for a keypress.
void GameManager::showGameOverBanner(int winner) {
    gotoxy(22, 11);
    std::cout << "**************************";
    gotoxy(22, 12);
    if (winner == 1) {
        std::cout << "*   PLAYER 1 WINS!       *";
    }
    else if (winner == 2) {
        std::cout << "*   PLAYER 2 WINS!       *";
    }
    else {
        std::cout << "*      IT'S A TIE!       *";
    }
    gotoxy(22, 13);
    std::cout << "**************************";

    gotoxy(18, 23);
    std::cout << "Press any key to return to menu...";
    Sleep(400);
	while (_kbhit()) {
        readKey();
    }
	readKey();
}
