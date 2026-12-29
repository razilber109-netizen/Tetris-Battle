#include <cstdlib>
#include <iostream>
#include "Board.h"
#include "point.h"
#include "io_utils.h"

// Sets all cells in the grid back to empty.
void Board::clear() {
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            grid[i][j] = 0;
        }
    }
}

// Validates that every block of the piece (plus optional offset) is inside the board and unoccupied.
bool Board::isValidPosition(const Tetromino& piece, int offsetX, int offsetY) const {
    for (int i = 0; i < piece.getBlockCount(); ++i) {
        const Point& p = piece.getPoint(i);
        int boardX = p.getX() + offsetX;
        int boardY = p.getY() + offsetY;

        if (boardX < 0 || boardX >= BOARD_WIDTH ||
            boardY < 0 || boardY >= BOARD_HEIGHT) {
            return false;
        }
        if (grid[boardY][boardX] != 0) {
            return false;
        }
    }
    return true;
}

// Writes the piece's type ID into the grid cells it currently occupies.
void Board::lockPiece(const Tetromino& piece) {
    for (int i = 0; i < piece.getBlockCount(); ++i) {
        const Point& p = piece.getPoint(i);
        int boardX = p.getX();
        int boardY = p.getY();

        if (boardX >= 0 && boardX < BOARD_WIDTH &&
            boardY >= 0 && boardY < BOARD_HEIGHT) {
            grid[boardY][boardX] = piece.getType();
        }
    }
}

// Compacts non-full rows downward and clears the vacated rows at the top.
int Board::clearFullLines() {
    int linesCleared = 0;
    int writeRow = BOARD_HEIGHT - 1;
    bool isFullLine;

    // Scan from bottom to top and compact non-full rows toward the bottom.
    for (int readRow = BOARD_HEIGHT - 1; readRow >= 0; --readRow) {
        isFullLine = true;
        for (int col = 0; col < BOARD_WIDTH; ++col) {
            if (grid[readRow][col] == 0) {
                isFullLine = false;
                break;
            }
        }
        if (isFullLine) {
            linesCleared++;
        }
        else {
            if (readRow < writeRow) {
                for (int col = 0; col < BOARD_WIDTH; ++col) {
                    grid[writeRow][col] = grid[readRow][col];
                }
            }
            writeRow--;
        }
    }
    for (int row = writeRow; row >= 0; --row) {
        for (int col = 0; col < BOARD_WIDTH; ++col) {
            grid[row][col] = 0;
        }
    }
    return linesCleared;
}

// Clears a single cell if it is inside the board bounds.
void Board::clearCell(int row, int col) {
    if (row >= 0 && row < BOARD_HEIGHT && col >= 0 && col < BOARD_WIDTH) {
        grid[row][col] = EMPTY_CELL;
    }
}

// Clears an entire row and collapses every row above it down by one.
void Board::clearRow(int row) {
    if (row < 0 || row >= BOARD_HEIGHT) {
        return;
    }

    for (int r = row; r > 0; --r) {
        for (int c = 0; c < BOARD_WIDTH; ++c) {
            grid[r][c] = grid[r - 1][c];
        }
    }
    for (int c = 0; c < BOARD_WIDTH; ++c) {
        grid[0][c] = EMPTY_CELL;
    }
}

// Returns the height of the highest occupied row (0 if empty, up to BOARD_HEIGHT if row 0 is occupied).
int Board::getHighestOccupiedHeight() const {
    for (int row = 0; row < BOARD_HEIGHT; ++row) {
        for (int col = 0; col < BOARD_WIDTH; ++col) {
            if (grid[row][col] != EMPTY_CELL) {
                return BOARD_HEIGHT - row;
            }
        }
    }
    return 0;
}

// Pushes the board up by count rows and appends garbage rows with explicit gap columns.
bool Board::addGarbageLines(int count, int hole1, int hole2) {
    if (count <= 0) {
        return true;
    }

    if (count > BOARD_HEIGHT) {
        count = BOARD_HEIGHT;
    }

    // Check whether any occupied cell in the top count rows would be pushed out of bounds.
    for (int i = 0; i < count; ++i) {
        for (int col = 0; col < BOARD_WIDTH; ++col) {
            if (grid[i][col] != EMPTY_CELL) {
                return false;
            }
        }
    }

    // Shift existing board contents upward by count rows.
    for (int row = 0; row < BOARD_HEIGHT - count; ++row) {
        for (int col = 0; col < BOARD_WIDTH; ++col) {
            grid[row][col] = grid[row + count][col];
        }
    }

    // Fill the newly exposed bottom rows with garbage blocks except at the two hole columns.
    for (int row = BOARD_HEIGHT - count; row < BOARD_HEIGHT; ++row) {
        for (int col = 0; col < BOARD_WIDTH; ++col) {
            if (col != hole1 && col != hole2) {
                grid[row][col] = GARBAGE_CELL;
            }
            else {
                grid[row][col] = EMPTY_CELL;
            }
        }
    }

    return true;
}

// Pushes the board up by count rows and appends garbage rows; fails if top rows would overflow.
bool Board::addGarbageLines(int count) {
    if (count <= 0) {
        return true;
    }

    // Per spec, all garbage lines added in the same attack share the same two random hole columns.
    int hole1 = std::rand() % BOARD_WIDTH;
    int hole2 = std::rand() % BOARD_WIDTH;

    while (hole2 == hole1) {
        hole2 = std::rand() % BOARD_WIDTH;
    }

    return addGarbageLines(count, hole1, hole2);
}

// Draws the left/right vertical walls ('|') and bottom horizontal border ('-').
void Board::drawBorders(int leftX, int topY) const {
    if (isSilentMode()) return;
    for (int r = 0; r < BOARD_HEIGHT; ++r) {
        gotoxy(leftX - 1, topY + r);
        std::cout << '|';

        gotoxy(leftX + BOARD_WIDTH, topY + r);
        std::cout << '|';
    }

    gotoxy(leftX - 1, topY + BOARD_HEIGHT);
    for (int c = 0; c <= BOARD_WIDTH + 1; ++c) {
        std::cout << '-';
    }
}

// Renders all grid cells: spaces for empty, '%' for garbage, and '#' for locked Tetromino blocks.
void Board::draw(int leftX, int topY, bool useColor) const {
    if (isSilentMode()) return;
    int lastColor = -1; // Tracks active color to avoid redundant console calls.

    for (int r = 0; r < BOARD_HEIGHT; ++r) {
        gotoxy(leftX, topY + r); // Move cursor once per row instead of once per cell.

        for (int c = 0; c < BOARD_WIDTH; ++c) {
            int cell = grid[r][c];
            char symbol = ' ';
            int color = COLOR_DEFAULT;

            if (cell == GARBAGE_CELL) {
                symbol = '%';
                color = COLOR_GARBAGE;
            }
            else if (cell != EMPTY_CELL) {
                symbol = '#';
                color = getColorForType(static_cast<TetrominoType>(cell));
            }

            if (useColor && color != lastColor) {
                setTextColor(color);
                lastColor = color;
            }
            std::cout << symbol;
        }
    }

    if (useColor && lastColor != COLOR_DEFAULT) {
        resetTextColor();
    }
}