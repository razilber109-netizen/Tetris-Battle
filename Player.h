#pragma once
#include <string>
#include "Board.h"
#include "Tetromino.h"
#include "GameConfig.h"
#include "PieceSequence.h"
#include "ReplayManager.h"

// Indices into a player's control-key array.
enum KeyIndex {
    KEY_LEFT = 0,
    KEY_RIGHT,
    KEY_ROTATE_CW,
    KEY_ROTATE_CCW,
    KEY_DROP,
    KEY_HARD_DROP,
    NUM_KEYS = 6
};

// Manages one player's board, active/next pieces, score, controls, and garbage handling.
class Player {
public:
    Player(int boardX, int boardY, const char playerKeys[NUM_KEYS], PieceSequence& seq,
        const char* playerLabel = "PLAYER");
    virtual ~Player();

    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    // Resets score, board, and spawns the initial current and next pieces.
    virtual void init();

    // Handles a keyboard input; returns true if the key belongs to this player.
    // If linesClearedOut is non-null, writes how many lines were cleared (e.g., on hard drop).
    virtual bool handleKeyPress(char key, int* linesClearedOut = nullptr);

    // Advances gravity by one step; returns the number of cleared lines if the piece locked.
    int  updateStep();

    // Runs one AI action tick; timing values describe gravity's current game-loop phase.
    virtual int performTickAction(int = 0, int = TICKS_PER_STEP) { return 0; }

    // Polymorphic replay hooks overridden by ReplayPlayer.
    virtual bool hasPendingCycleAction(int /*cycle*/) const { return false; }
    virtual int executePendingCycleAction(int /*cycle*/) { return 0; }

    // Identifies whether this player is controlled by the AI.
    virtual bool isComputer() const { return false; }

    // Attaches a ReplayManager for recording moves in -save mode.
    void setRecorder(ReplayManager* rec, bool isPlayerA, const int* cyclePtr);

    // Applies incoming garbage lines from the opponent and adjusts/checks the active piece.
    void receiveGarbageLines(int count);
    void receiveGarbageLines(int count, int hole1, int hole2);

    // Redraws the borders, board cells, score header, NEXT preview, and active piece.
    void drawFull();

    // Updates the score and cleared-line counters printed inside the side panel.
    void updateScoreDisplay();

    // Displays a temporary status alert (e.g., garbage sent/received) below the side panel.
    void showStatusAlert(const std::string& message, int color, int durationTicks = 30);

    // Counts down the active status alert and clears it from screen when it expires.
    void tickStatusAlert();

    void setColorMode(bool enabled) { colorMode = enabled; }
    bool isGameOver() const { return gameOver; }
    int  getScore() const { return score; }
    int  getLinesCleared() const { return linesClearedCount; }
    int  getBoardHeight() const { return board.getHighestOccupiedHeight(); }
    const char* getLabel() const { return label; }

protected:
    Board board;
    Tetromino* currentPiece = nullptr;
    bool gameOver;

    // Constructor for derived players that do not use keyboard controls (e.g., AI).
    Player(int boardX, int boardY, PieceSequence& seq, const char* playerLabel = "PLAYER");

    // Returns the type following the active piece in the shared sequence.
    TetrominoType getNextPieceType();

    // Promotes nextPiece into currentPiece and fetches a new preview piece.
    virtual void spawnNewPiece();

    // Moves currentPiece by (dx, dy) if the destination is valid.
    void tryMove(int dx, int dy);

    // Rotates currentPiece if collision-free; returns true if the piece rotated.
    bool tryRotate(bool clockwise);

    // Instantly drops currentPiece to the lowest valid row and locks it.
    int  executeHardDrop();

    // Executes a single player action (recording it first when a recorder is attached).
    int  executeAction(MoveAction action, bool* succeeded = nullptr);

private:
    int boardLeftX;           // Console X coordinate of column 0 of this player's board.
    int boardTopY;            // Console Y coordinate of row 0 of this player's board.
    int score;
    int linesClearedCount;
    bool colorMode;
    char keys[NUM_KEYS];      // Lowercase key bindings for this player.
    PieceSequence& sequence;  // Reference to the shared piece sequence.
    size_t currentPieceIndex; // Current position inside the shared sequence.
    Tetromino* nextPiece = nullptr;
    const char* label;        // Title printed at the top of the player's side panel.
    std::string statusMessage;
    int statusColor = COLOR_DEFAULT;
    int statusTicksLeft = 0;
    ReplayManager* recorder = nullptr;
    bool recordAsPlayerA = true;
    const int* currentCyclePtr = nullptr;

    // Locks currentPiece onto the board, clears full lines, updates score, and spawns the next piece.
    int  lockAndProcessLines();

    // Shared post-processing after garbage lines are added to the board.
    void finishGarbageReceive(bool survived);

    // Advances a DrillPiece by one step: descends, destroys a block below, or vanishes at the floor.
    void handleDrillStep();

    // Draws the bordered info panel frame, player title, and "NEXT:" header.
    void drawInfoPanel() const;

    // Renders the current status alert padded to 16 chars below the side panel.
    void drawStatusAlert() const;
};