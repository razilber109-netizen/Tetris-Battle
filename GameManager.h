#pragma once
#include <string>
#include "Player.h"
#include "GameConfig.h"
#include "ComputerPlayer.h"
#include "ReplayManager.h"
#include "RunConfig.h"

// Selects which combination of human and AI players compete in a match.
enum class GameMode {
    HUMAN_VS_HUMAN,
    HUMAN_VS_COMPUTER,
    COMPUTER_VS_COMPUTER
};

// Controls the main menu, match lifecycle, two-player game loop, and garbage exchange.
class GameManager {
public:
    GameManager(const RunConfig& config = RunConfig());
    ~GameManager();

    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    // Runs the top-level menu loop (or replay in -load mode) and returns process exit code.
    int run();

private:
    RunConfig runConfig;         // Replay mode, folder path, and silent-run configuration.
    ReplayManager replayManager; // Records or loads replay files in -save / -load modes.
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
    int currentCycle = 0;
    int tickCounter = 0;
    std::string lastWinnerCode;
    SpeedMode speedMode;

    // Menu and UI screens.
    void showMenu() const;
    void drawSpeedIndicator() const;
    void showInstructions() const;
    void showGameOverBanner(int winner) const;

    // Match lifecycle helpers.
    int runLoadMode();
    void startNewGame(GameMode mode);
    void clearPlayers();
    Difficulty askDifficulty(const char* playerLabel);
    void deliverGarbage(Player* attacker, Player* defender, int garbageLines);
    void applyGarbageExchange(int p1Cleared, int p2Cleared);
    void resumeGame();
    void gameLoop();
    void runCurrentMatch();
    bool resolveTurnOutcome(int p1Cleared, int p2Cleared);
    MatchResult buildMatchResult() const;

    // Checks if either player lost, announces the winner, and returns true if the match ended.
    bool handleGameOverIfNeeded();

    // Converts the number of lines cleared in a single move into garbage lines for the opponent.
    int  calculateGarbage(int linesCleared) const;
};