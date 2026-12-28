#pragma once
#include "Player.h"
#include "GameConfig.h"
#include "ComputerPlayer.h"

// Selects which combination of human and AI players compete in a match.
enum class GameMode {
    HUMAN_VS_HUMAN,
    HUMAN_VS_COMPUTER,
    COMPUTER_VS_COMPUTER
};

// Controls the main menu, match lifecycle, two-player game loop, and garbage exchange.
class GameManager {
public:
    GameManager();
    ~GameManager();

    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    // Runs the top-level menu loop until the user exits.
    void run();

private:
    PieceSequence pieceSequence; // Shared piece order for both players.

    Player* player1 = nullptr;
    Player* player2 = nullptr;

    enum class SpeedMode {
        NORMAL,
        FAST_4X,
        FAST_8X
    };

    bool isGamePaused; // True when a match is paused via ESC and can be resumed.
    bool isColorMode;  // True when colored Tetromino rendering is enabled.
    SpeedMode speedMode;

    // Menu and UI screens.
    void showMenu() const;
    void drawSpeedIndicator() const;
    void showInstructions() const;
    void showGameOverBanner(int winner) const;

    // Match lifecycle helpers.
    void startNewGame(GameMode mode);
    void clearPlayers();
    Difficulty askDifficulty(const char* playerLabel);
    void applyGarbageExchange(int p1Cleared, int p2Cleared);
    void resumeGame();
    void gameLoop();
    void runCurrentMatch();
    bool resolveTurnOutcome(int p1Cleared, int p2Cleared);

    // Checks if either player lost, announces the winner, and returns true if the match ended.
    bool handleGameOverIfNeeded();

    // Converts the number of lines cleared in a single move into garbage lines for the opponent.
    int  calculateGarbage(int linesCleared) const;
};