#include "GameManager.h"
#include "io_utils.h"
#include <iostream>
#include <conio.h>   
#include <windows.h> 
#include <cstdlib>   
#include <ctime>                                                       

static const char P1_KEYS[Player::NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
static const char P2_KEYS[Player::NUM_KEYS] = { 'j', 'l', 'i', 'u', 'k', 'm' };

GameManager::GameManager()
    : pieceSequence(),
    player1(GameConfig::PLAYER1_X, GameConfig::BOARDS_Y, P1_KEYS, pieceSequence),
    player2(GameConfig::PLAYER2_X, GameConfig::BOARDS_Y, P2_KEYS, pieceSequence),
    isGamePaused(false),
    isColorMode(true) {
    // אתחול מחולל המספרים האקראיים כדי שהמשחק לא יחזור על עצמו
    srand((unsigned int)time(nullptr));
}

void GameManager::clearScreen() const {
    system("cls");
}

int GameManager::calculateGarbage(int linesCleared) const {
    switch (linesCleared) {
    case 2: return GameConfig::GARBAGE_DOUBLE;
    case 3: return GameConfig::GARBAGE_TRIPLE;
    case 4: return GameConfig::GARBAGE_TETRIS;
    default: return 0;                        
    }
}

void GameManager::run() {
    hideCursor();

    char choice = 0;
    while (choice != '9') {
        clearScreen();
        showMenu();

        choice = (char)_getch();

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

    clearScreen();
    gotoxy(0, 0);
    std::cout << "Exiting game. Goodbye!\n";
}

void GameManager::showMenu() const {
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

void GameManager::showInstructions() const {
    clearScreen();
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

    _getch();
}

void GameManager::startNewGame() {
    isGamePaused = false;

    pieceSequence.reset(); 
    player1.setColorMode(isColorMode);
    player2.setColorMode(isColorMode);
    player1.init();
    player2.init();

    clearScreen();

    player1.drawFull();
    player2.drawFull();

    gameLoop();
}

void GameManager::resumeGame() {
    player1.setColorMode(isColorMode);
    player2.setColorMode(isColorMode);

    clearScreen();

    player1.drawFull();
    player2.drawFull();

    gameLoop();
}

void GameManager::gameLoop() {
    int tickCounter = 0;
    const int TICKS_PER_STEP = 6;
    const int SLEEP_MS = 50;      

    while (true) {
        if (_kbhit()) {
            char key = (char)_getch();

            if (key == 27) { 
                isGamePaused = true;
                return; 
            }

            if (!player1.handleKeyPress(key)) {
                player2.handleKeyPress(key);
            }
        }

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

            bool p1Lost = player1.isGameOver();
            bool p2Lost = player2.isGameOver();

            if (p1Lost || p2Lost) {
                isGamePaused = false; 

                int winner = 0;
                if (p1Lost && !p2Lost) {
                    winner = 2; 
                }
                else if (p2Lost && !p1Lost) {
                    winner = 1; 
                }
                else {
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
                return; 
            }
        }

        Sleep(SLEEP_MS);
    }
}

void GameManager::showGameOverBanner(int winner) const {
    gotoxy(28, 11);
    std::cout << "**************************";
    gotoxy(28, 12);
    if (winner == 1) {
        std::cout << "*   PLAYER 1 WINS!       *";
    }
    else if (winner == 2) {
        std::cout << "*   PLAYER 2 WINS!       *";
    }
    else {
        std::cout << "*      IT'S A TIE!       *";
    }
    gotoxy(28, 13);
    std::cout << "**************************";

    gotoxy(24, 15);
    std::cout << "Press any key to return to menu...";
    _getch();
}
