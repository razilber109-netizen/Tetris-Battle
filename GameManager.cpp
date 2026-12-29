#include "GameManager.h"
#include "ReplayPlayer.h"
#include "io_utils.h"
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <conio.h>   
#include <windows.h>                                                  

// Default key bindings for Player 1 (left board) and Player 2 (right board):
// { LEFT, RIGHT, ROTATE_CW, ROTATE_CCW, DROP, HARD_DROP }.
static const char P1_KEYS[NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
static const char P2_KEYS[NUM_KEYS] = { 'j', 'l', 'i', 'u', 'k', 'm' };
static constexpr char ESC_KEY = 27;
static constexpr char FAST_MODE_KEY = 'f';

// Reads a key from console input, discarding two-byte extended keys (arrows, F-keys).
static int readKey() {
    int ch = _getch();
    if (ch == 0 || ch == 0xE0) {
        _getch();
        return -1;
    }
    return ch;
}

// Initializes the game manager with no active players and color mode enabled.
GameManager::GameManager(const RunConfig& config)
    : runConfig(config),
    replayManager(),
    pieceSequence(),
    player1(nullptr),
    player2(nullptr),
    isGamePaused(false),
    isColorMode(true),
    currentCycle(0),
    tickCounter(0),
    lastWinnerCode(),
    speedMode(SpeedMode::NORMAL) {}

GameManager::~GameManager() {
    clearPlayers();
}

// Deletes any active player instances and resets both pointers to nullptr.
void GameManager::clearPlayers() {
    delete player1;
    delete player2;
    player1 = nullptr;
    player2 = nullptr;
}
// Returns how many garbage lines to send to the opponent based on lines cleared simultaneously.
int GameManager::calculateGarbage(int linesCleared) const {
    switch (linesCleared) {
    case 2: return GARBAGE_DOUBLE;
    case 3: return GARBAGE_TRIPLE;
    case 4: return GARBAGE_TETRIS;
    }

    return GARBAGE_SINGLE;
}

// Delivers garbage lines from attacker to defender using mode-appropriate gap columns.
void GameManager::deliverGarbage(Player* attacker, Player* defender, int garbageLines) {
    if (garbageLines <= 0 || defender->isGameOver()) {
        return;
    }

    attacker->showStatusAlert("SENT +" + std::to_string(garbageLines) + " GARB!", COLOR_S);
    defender->showStatusAlert("+" + std::to_string(garbageLines) + " GARBAGE IN!", COLOR_Z);

    if (runConfig.mode == RunMode::SAVE) {
        int hole1 = std::rand() % BOARD_WIDTH;
        int hole2 = std::rand() % BOARD_WIDTH;
        while (hole2 == hole1) {
            hole2 = std::rand() % BOARD_WIDTH;
        }
        replayManager.recordGarbageGaps(hole1, hole2);
        defender->receiveGarbageLines(garbageLines, hole1, hole2);
    }
    else if (runConfig.mode == RunMode::LOAD) {
        int hole1 = 0;
        int hole2 = 1;
        if (!replayManager.getNextGarbageGaps(hole1, hole2)) {
            hole1 = 0;
            hole2 = 1;
        }
        defender->receiveGarbageLines(garbageLines, hole1, hole2);
    }
    else {
        defender->receiveGarbageLines(garbageLines);
    }
}

// Sends garbage lines to the opponent according to the rules in calculateGarbage().
void GameManager::applyGarbageExchange(int p1Cleared, int p2Cleared) {
    deliverGarbage(player1, player2, calculateGarbage(p1Cleared));
    deliverGarbage(player2, player1, calculateGarbage(p2Cleared));
}

// Builds a MatchResult snapshot from the finished match state.
MatchResult GameManager::buildMatchResult() const {
    MatchResult result;
    result.winner = lastWinnerCode;
    result.endCycle = currentCycle;
    result.p1Height = player1->getBoardHeight();
    result.p1Score = player1->getScore();
    result.p2Height = player2->getBoardHeight();
    result.p2Score = player2->getScore();
    return result;
}

// Runs a deterministic replay from files (visual or silent) and returns the exit code.
int GameManager::runLoadMode() {
    setSilentMode(runConfig.silent);
    hideCursor();

    std::vector<SpawnedPiece> loadedPieces;
    std::string errorMessage;
    if (!replayManager.loadAll(runConfig, loadedPieces, errorMessage)) {
        setSilentMode(false);
        std::cerr << "Error loading replay: " << errorMessage << '\n';
        return 1;
    }

    isGamePaused = false;
    speedMode = SpeedMode::NORMAL;
    clearPlayers();
    pieceSequence.loadFixedSequence(loadedPieces);

    player1 = new ReplayPlayer(PLAYER1_X, BOARDS_Y, pieceSequence,
        replayManager.getPlayerAMoves(), "PLAYER A");
    player2 = new ReplayPlayer(PLAYER2_X, BOARDS_Y, pieceSequence,
        replayManager.getPlayerBMoves(), "PLAYER B");

    currentCycle = 0;
    tickCounter = 0;
    lastWinnerCode.clear();

    player1->init();
    player2->init();

    runCurrentMatch();

    setSilentMode(false);

    if (runConfig.silent) {
        MatchResult actual = buildMatchResult();
        std::string diff;
        if (ReplayManager::compareResults(replayManager.getExpectedResult(), actual, diff)) {
            std::cout << "TEST PASSED\n";
            return 0;
        }
        std::cout << "TEST FAILED\n" << diff;
        return 1;
    }

    return 0;
}

// Displays the main menu in a loop and dispatches the user's selected option.
int GameManager::run() {
    if (runConfig.mode == RunMode::LOAD) {
        return runLoadMode();
    }

    hideCursor();

    char choice = 0;
    while (choice != '9') {
        clear_screen();
        showMenu();

        int rawKey = readKey();
        if (rawKey < 0) {
            continue;
        }
        choice = static_cast<char>(rawKey);

        switch (choice) {
        case '1':
            startNewGame(GameMode::HUMAN_VS_HUMAN);
            break;
        case '2':
            startNewGame(GameMode::HUMAN_VS_COMPUTER);
            break;
        case '3':
            startNewGame(GameMode::COMPUTER_VS_COMPUTER);
            break;
        case '4':
            if (isGamePaused && player1 != nullptr && player2 != nullptr) {
                resumeGame();
            }
            break;
        case '5':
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
    return 0;
}

// Renders the main menu options (showing Continue only when a match is paused).
void GameManager::showMenu() const {
    gotoxy(22, 5);
    std::cout << "=============================";
    gotoxy(22, 6);
    std::cout << "    TETRIS BATTLE - MENU     ";
    gotoxy(22, 7);
    std::cout << "=============================";

    gotoxy(22, 9);
    std::cout << "(1) Human vs Human";

    gotoxy(22, 10);
    std::cout << "(2) Human vs Computer (Human on left)";

    gotoxy(22, 11);
    std::cout << "(3) Computer vs Computer";

    if (isGamePaused) {
        gotoxy(22, 12);
        std::cout << "(4) Continue a paused game";
    }

    gotoxy(22, 13);
    std::cout << "(5) Toggle Color Mode [Current: "
        << (isColorMode ? "ON" : "OFF") << "]";

    gotoxy(22, 14);
    std::cout << "(8) Instructions and keys";

    gotoxy(22, 15);
    std::cout << "(9) EXIT";

    gotoxy(22, 17);
    std::cout << "Please select an option: ";
}

// Displays the controls for both players, special blocks, and waits for any key to return to the menu.
void GameManager::showInstructions() const {
    clear_screen();
    gotoxy(10, 2);
    std::cout << "--- GAME INSTRUCTIONS & KEYS ---";

    gotoxy(10, 4);
    std::cout << "Player 1 (Left):";
    gotoxy(10, 5);
    std::cout << "A/a: Left | D/d: Right | W/w: Rotate CW | Q/q: Rotate CCW";
    gotoxy(10, 6);
    std::cout << "S/s: Drop (2 rows) | X/x: Hard Drop";

    gotoxy(10, 8);
    std::cout << "Player 2 (Right - ignored for Computer):";
    gotoxy(10, 9);
    std::cout << "J/j: Left | L/l: Right | I/i: Rotate CW | U/u: Rotate CCW";
    gotoxy(10, 10);
    std::cout << "K/k: Drop (2 rows) | M/m: Hard Drop";

    gotoxy(10, 12);
    std::cout << "Special Blocks:";
    gotoxy(10, 13);
    std::cout << DRILL_CHAR << " (Drill): Drills down to floor (locks sideways/drop on hit).";
    gotoxy(10, 14);
    std::cout << LASER_CHAR << " (Laser): Clears landed row (" << SCORE_SINGLE << " pts, no garbage).";

    gotoxy(10, 16);
    std::cout << "Garbage: Clear 2/3/4 lines to send "
        << GARBAGE_DOUBLE << "/" << GARBAGE_TRIPLE << "/" << GARBAGE_TETRIS << " lines.";

    gotoxy(10, 18);
    std::cout << "ESC: Pause and return to menu.";
    gotoxy(10, 19);
    std::cout << "F/f: Cycle speed: normal > 4x > 8x.";
    gotoxy(10, 21);
    std::cout << "Press any key to return to menu...";

    readKey();
}

// Prompts the user to pick an AI difficulty level for the specified board side.
Difficulty GameManager::askDifficulty(const char* playerLabel) {
    clear_screen();
    gotoxy(22, 6);
    std::cout << "Select difficulty for " << playerLabel << ":";
    gotoxy(25, 9);
    std::cout << "(1) BEST";
    gotoxy(25, 10);
    std::cout << "(2) GOOD";
    gotoxy(25, 11);
    std::cout << "(3) NOVICE";
    gotoxy(22, 13);
    std::cout << "Please select an option: ";

    while (true) {
        int rawKey = readKey();
        if (rawKey < 0) {
            continue;
        }
        switch (static_cast<char>(rawKey)) {
        case '1': return Difficulty::BEST;
        case '2': return Difficulty::GOOD;
        case '3': return Difficulty::NOVICE;
        default: break;
        }
    }
}

// Allocates players according to mode, resets sequence/state, and enters the game loop.
void GameManager::startNewGame(GameMode mode) {
    Difficulty p1Diff = Difficulty::BEST;
    Difficulty p2Diff = Difficulty::BEST;

    if (mode == GameMode::HUMAN_VS_COMPUTER) {
        p2Diff = askDifficulty("Computer (Right)");
    }
    else if (mode == GameMode::COMPUTER_VS_COMPUTER) {
        p1Diff = askDifficulty("Computer 1 (Left)");
        p2Diff = askDifficulty("Computer 2 (Right)");
    }

    isGamePaused = false;
    clearPlayers();

    if (mode == GameMode::HUMAN_VS_HUMAN) {
        player1 = new Player(PLAYER1_X, BOARDS_Y, P1_KEYS, pieceSequence, "PLAYER 1");
        player2 = new Player(PLAYER2_X, BOARDS_Y, P2_KEYS, pieceSequence, "PLAYER 2");
    }
    else if (mode == GameMode::HUMAN_VS_COMPUTER) {
        player1 = new Player(PLAYER1_X, BOARDS_Y, P1_KEYS, pieceSequence, "HUMAN");
        player2 = new ComputerPlayer(PLAYER2_X, BOARDS_Y, pieceSequence, p2Diff, "COMPUTER");
    }
    else {
        player1 = new ComputerPlayer(PLAYER1_X, BOARDS_Y, pieceSequence, p1Diff, "COMPUTER 1");
        player2 = new ComputerPlayer(PLAYER2_X, BOARDS_Y, pieceSequence, p2Diff, "COMPUTER 2");
    }

    currentCycle = 0;
    tickCounter = 0;
    lastWinnerCode.clear();

    if (runConfig.mode == RunMode::SAVE) {
        speedMode = SpeedMode::NORMAL;
        replayManager.clear();
        player1->setRecorder(&replayManager, true, &currentCycle);
        player2->setRecorder(&replayManager, false, &currentCycle);
    }

    pieceSequence.reset();
    player1->init();
    player2->init();

    runCurrentMatch();
}

// Shows the current game speed above the boards and clears any leftover text.
void GameManager::drawSpeedIndicator() const {
    if (isSilentMode()) return;
    const char* label = "[F] SPEED: NORMAL";
    if (speedMode == SpeedMode::FAST_4X) {
        label = "[F] SPEED: FAST (4x)";
    }
    else if (speedMode == SpeedMode::FAST_8X) {
        label = "[F] SPEED: FAST (8x)";
    }

    gotoxy(30, 0);
    std::cout << label << "    " << std::flush;
}

// Applies the active color mode, redraws both boards, and enters the game loop.
void GameManager::runCurrentMatch() {
    player1->setColorMode(isColorMode);
    player2->setColorMode(isColorMode);

    clear_screen();

    player1->drawFull();
    player2->drawFull();
    if (runConfig.mode == RunMode::NORMAL) {
        drawSpeedIndicator();
    }

    gameLoop();
}

// Applies any updated color setting, redraws both boards, and continues the paused match.
void GameManager::resumeGame() {
    runCurrentMatch();
}

// Sends any earned garbage lines and returns true if the match ended on this step.
bool GameManager::resolveTurnOutcome(int p1Cleared, int p2Cleared) {
    applyGarbageExchange(p1Cleared, p2Cleared);
    return handleGameOverIfNeeded();
}

// Determines the winner if one or both players topped out (breaking simultaneous ties by score).
bool GameManager::handleGameOverIfNeeded() {
    bool p1Lost = player1->isGameOver();
    bool p2Lost = player2->isGameOver();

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
        if (player1->getScore() > player2->getScore()) {
            winner = 1;
        }
        else if (player2->getScore() > player1->getScore()) {
            winner = 2;
        }
        else {
            winner = 0;
        }
    }

    if (winner == 1) {
        lastWinnerCode = "A";
    }
    else if (winner == 2) {
        lastWinnerCode = "B";
    }
    else {
        lastWinnerCode = "TIE";
    }

    if (runConfig.mode == RunMode::SAVE) {
        MatchResult result = buildMatchResult();
        std::string saveError;
        if (!replayManager.saveAll(runConfig, pieceSequence.getRecordedPieces(), result, saveError)) {
            std::cerr << "Error saving replay: " << saveError << '\n';
        }
    }

    showGameOverBanner(winner);
    return true;
}

// Runs the real-time match loop: drains pending keypresses, steps AI/replay, and applies periodic gravity.
void GameManager::gameLoop() {
    while (true) {
        if (runConfig.mode == RunMode::LOAD) {
            // Replay recorded moves for this cycle without reading any live keyboard input.
            while (player1->hasPendingCycleAction(currentCycle)) {
                int c = player1->executePendingCycleAction(currentCycle);
                if (resolveTurnOutcome(c, 0)) {
                    return;
                }
            }
            while (player2->hasPendingCycleAction(currentCycle)) {
                int c = player2->executePendingCycleAction(currentCycle);
                if (resolveTurnOutcome(0, c)) {
                    return;
                }
            }
        }
        else {
            // Process all buffered keyboard inputs so human players stay responsive.
            while (_kbhit()) {
                int rawKey = readKey();
                if (rawKey < 0) {
                    continue;
                }
                char key = static_cast<char>(rawKey);

                if (key == ESC_KEY) {
                    isGamePaused = true;
                    return;
                }
                if (runConfig.mode == RunMode::NORMAL && (key == FAST_MODE_KEY || key == 'F')) {
                    switch (speedMode) {
                    case SpeedMode::NORMAL:
                        speedMode = SpeedMode::FAST_4X;
                        break;
                    case SpeedMode::FAST_4X:
                        speedMode = SpeedMode::FAST_8X;
                        break;
                    case SpeedMode::FAST_8X:
                        speedMode = SpeedMode::NORMAL;
                        break;
                    }
                    tickCounter = 0;
                    drawSpeedIndicator();
                    continue;
                }

                int p1Cleared = 0;
                int p2Cleared = 0;
                if (!player1->handleKeyPress(key, &p1Cleared)) {
                    player2->handleKeyPress(key, &p2Cleared);
                }

                if (resolveTurnOutcome(p1Cleared, p2Cleared)) {
                    return;
                }
            }

            // Let any computer-controlled player perform one action step when ready.
            const int aiTicksPerStep = (runConfig.mode == RunMode::NORMAL)
                ? (speedMode == SpeedMode::NORMAL ? TICKS_PER_STEP
                    : speedMode == SpeedMode::FAST_4X ? FAST_TICKS_PER_STEP : FASTEST_TICKS_PER_STEP)
                : TICKS_PER_STEP;
            int p1AiCleared = player1->performTickAction(tickCounter, aiTicksPerStep);
            if (resolveTurnOutcome(p1AiCleared, 0)) {
                return;
            }
            int p2AiCleared = player2->performTickAction(tickCounter, aiTicksPerStep);
            if (resolveTurnOutcome(0, p2AiCleared)) {
                return;
            }
        }

        const int ticksPerStep = (runConfig.mode == RunMode::NORMAL)
            ? (speedMode == SpeedMode::NORMAL ? TICKS_PER_STEP
                : speedMode == SpeedMode::FAST_4X ? FAST_TICKS_PER_STEP : FASTEST_TICKS_PER_STEP)
            : TICKS_PER_STEP;

        // Advance gravity according to the active game speed.
        tickCounter++;
        if (tickCounter >= ticksPerStep) {
            tickCounter = 0;

            int p1Cleared = player1->updateStep();
            int p2Cleared = player2->updateStep();

            if (resolveTurnOutcome(p1Cleared, p2Cleared)) {
                return;
            }
        }

        player1->tickStatusAlert();
        player2->tickStatusAlert();

        currentCycle++;
        const int delayMs = (runConfig.mode == RunMode::NORMAL)
            ? (speedMode == SpeedMode::NORMAL ? SLEEP_MS
                : speedMode == SpeedMode::FAST_4X ? FAST_SLEEP_MS : FASTEST_SLEEP_MS)
            : SLEEP_MS;
        sleepMs(delayMs);
    }
}

// Displays the winner banner centered between both boards and waits for a keypress.
void GameManager::showGameOverBanner(int winner) const {
    if (isSilentMode()) return;
    static constexpr int BANNER_INNER_WIDTH = 24;

    std::string message;
    if (winner == 1) {
        message = std::string(player1->getLabel()) + " WINS!";
    }
    else if (winner == 2) {
        message = std::string(player2->getLabel()) + " WINS!";
    }
    else {
        message = "IT'S A TIE!";
    }

    int textLen = static_cast<int>(message.size());
    int totalPadding = (textLen < BANNER_INNER_WIDTH) ? (BANNER_INNER_WIDTH - textLen) : 0;
    int leftPad = totalPadding / 2;
    int rightPad = totalPadding - leftPad;

    gotoxy(27, 11);
    std::cout << "**************************";
    gotoxy(27, 12);
    std::cout << '*' << std::string(leftPad, ' ') << message << std::string(rightPad, ' ') << '*';
    gotoxy(27, 13);
    std::cout << "**************************" << std::flush;

    if (runConfig.mode == RunMode::LOAD) {
        sleepMs(1500);
        return;
    }

    gotoxy(23, 23);
    std::cout << "Press any key to return to menu..." << std::flush;

    sleepMs(400);
    while (_kbhit()) {
        readKey();
    }
    readKey();
}

