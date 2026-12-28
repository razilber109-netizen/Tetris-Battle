#pragma once
#include "point.h"
#include "GameConfig.h"

// Identifies each Tetromino shape and special block (matches cell values in GameConfig.h).
enum class TetrominoType {
    NONE = EMPTY_CELL,
    I = 1,
    O = 2,
    T = 3,
    S = 4,
    Z = 5,
    J = 6,
    L = 7,
    // 8 is reserved for GARBAGE_CELL in GameConfig.h.
    DRILL = DRILL_CELL,
    LASER = LASER_CELL
};

// Maximum number of blocks in any piece (standard Tetrominoes use 4; special blocks use 1).
constexpr int BLOCKS_COUNT = 4;

// Returns the Windows console color code assigned to a given piece type.
int getColorForType(TetrominoType type);

class Tetromino;

// Creates the matching polymorphic piece for the given type.
Tetromino* createTetromino(TetrominoType type, int startX, int startY);

// Represents a (maximum) 4-block falling Tetris piece in board-local coordinates.
class Tetromino {
private:
    // Rotates active blocks 90 degrees around body[1] (pivot).
    void rotate(bool clockwise);

protected:
    Point body[BLOCKS_COUNT]; // Block positions relative to the board's top-left corner.
    TetrominoType type;
    int blockCount;

    // Initializes the 4 block positions according to the piece type and spawn origin.
    void initShape(int startX, int startY);

    // Helper constructor for empty or single-block pieces (skips initShape).
    Tetromino(TetrominoType _type, int startX, int startY, char symbol, int count);

    // Protected copy/assign prevents object slicing while allowing clone() and derived copies.
    Tetromino(const Tetromino&) = default;
    Tetromino& operator=(const Tetromino&) = default;

public:
    Tetromino();
    Tetromino(TetrominoType _type, int startX = SPAWN_X, int startY = SPAWN_Y);
    virtual ~Tetromino() = default;

    // Returns the numeric cell value stored on the board when locked.
    int getType() const { return static_cast<int>(type); }
    int getColor() const;
    int getBlockCount() const { return blockCount; }
    Point& getPoint(int index) { return body[index]; }
    const Point& getPoint(int index) const { return body[index]; }

    // Movement helpers in board coordinates (+X right, +Y down).
    void move(int dirX, int dirY);
    void moveUp() { move(0, -1); }

    // Polymorphic hooks overridden by special blocks.
    virtual void rotateClockwise();
    virtual void rotateCounterClockwise();
    virtual bool canMoveSideways() const { return true; }
    virtual bool canRotate() const { return type != TetrominoType::O && type != TetrominoType::NONE; }
    virtual bool canDrill() const { return false; }
    virtual bool isDrilling() const { return false; }
    virtual void startDrilling() {}
    virtual bool clearsRowOnLock() const { return false; }
    virtual Tetromino* clone() const { return new Tetromino(*this); }

    // Renders or clears the piece on screen relative to the board's top-left corner.
    void draw(int boardLeftX, int boardTopY, bool useColor = true) const;
    void erase(int boardLeftX, int boardTopY) const;
};

// Special 1x1 block ('V') that drills straight down once it hits any block.
class DrillPiece : public Tetromino {
private:
    bool drilling = false;

public:
    DrillPiece(int startX = SPAWN_X, int startY = SPAWN_Y)
        : Tetromino(TetrominoType::DRILL, startX, startY, DRILL_CHAR, 1) {}

    bool canDrill() const override { return true; }
    bool isDrilling() const override { return drilling; }
    void startDrilling() override { drilling = true; }

    // Cannot move left/right once drilling has started.
    bool canMoveSideways() const override { return !drilling; }

    // Single-block piece does not rotate.
    bool canRotate() const override { return false; }
    void rotateClockwise() override {}
    void rotateCounterClockwise() override {}

    Tetromino* clone() const override { return new DrillPiece(*this); }
};

// Special 1x1 block ('*') that clears the row it lands on without sending garbage.
class LaserPiece : public Tetromino {
public:
    LaserPiece(int startX = SPAWN_X, int startY = SPAWN_Y)
        : Tetromino(TetrominoType::LASER, startX, startY, LASER_CHAR, 1) {}

    // Single-block piece does not rotate.
    bool canRotate() const override { return false; }
    void rotateClockwise() override {}
    void rotateCounterClockwise() override {}

    Tetromino* clone() const override { return new LaserPiece(*this); }

    bool clearsRowOnLock() const override { return true; }
};