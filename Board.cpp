#include <iostream>
#include "Board.h"
#include "point.h"
#include "io_utils.h"

void Board::clear() {
    for (int i = 0; i < GameConfig::BOARD_HEIGHT; i++) {
        for (int j = 0; j < GameConfig::BOARD_WIDTH; j++) {
            grid[i][j] = 0;
        }
    }
}


bool Board::isValidPosition(const Tetromino& piece, int offsetX, int offsetY) const {
    for (int i = 0; i < Tetromino::BLOCKS_COUNT; ++i) {
        const Point& p = piece.getPoint(i);
        int boardX = p.getX() + offsetX;
        int boardY = p.getY() + offsetY;

        if (boardX < 0 || boardX >= GameConfig::BOARD_WIDTH ||
            boardY < 0 || boardY >= GameConfig::BOARD_HEIGHT) {
            return false;
        }
        if (grid[boardY][boardX] != 0) {
            return false;
        }
    }
    return true;
}

void Board::lockPiece(const Tetromino& piece) {
    for (int i = 0; i < Tetromino::BLOCKS_COUNT; ++i) {
        const Point& p = piece.getPoint(i);
        int boardX = p.getX();
        int boardY = p.getY();

        if (boardX >= 0 && boardX < GameConfig::BOARD_WIDTH &&
            boardY >= 0 && boardY < GameConfig::BOARD_HEIGHT) {
            grid[boardY][boardX] = piece.getType();
        }
    }
}
    


int Board::clearFullLines() {
	int linesCleared = 0;
    int writeRow = GameConfig::BOARD_HEIGHT - 1;
	bool isFullLine;

    // Scan from bottom to top and compact non-full rows toward the bottom.
    for (int readRow = GameConfig::BOARD_HEIGHT - 1; readRow >= 0; --readRow) {
        isFullLine = true;
        for (int col = 0; col < GameConfig::BOARD_WIDTH; ++col) {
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
                for (int col = 0; col < GameConfig::BOARD_WIDTH; ++col) {
                    grid[writeRow][col] = grid[readRow][col];
                }
            }
            writeRow--;
        }
    }
	for (int row = writeRow; row >= 0; --row) {
		for (int col = 0; col < GameConfig::BOARD_WIDTH; ++col) {
			grid[row][col] = 0;
		}
	}
    return linesCleared;
}

bool Board::addGarbageLines(int count) {
    if (count <= 0)
        return true;

    if (count > GameConfig::BOARD_HEIGHT)
        count = GameConfig::BOARD_HEIGHT;

    for (int i = 0; i < count; ++i) {
        for (int col = 0; col < GameConfig::BOARD_WIDTH; ++col) {
            if (grid[i][col] != 0) {
                return false;
            }
        }
    }
    for (int row = 0; row < GameConfig::BOARD_HEIGHT - count; ++row) {
		for (int col = 0; col < GameConfig::BOARD_WIDTH; ++col) {
			grid[row][col] = grid[row + count][col];
        }
    }
    // Garbage rows contain two random empty cells so they are not completely solid.
    int hole1 = rand() % GameConfig::BOARD_WIDTH;
    int hole2 = rand() % GameConfig::BOARD_WIDTH;

    while (hole2 == hole1)
        hole2 = rand() % GameConfig::BOARD_WIDTH;

	for (int row = GameConfig::BOARD_HEIGHT - count; row < GameConfig::BOARD_HEIGHT; ++row) {
		for (int col = 0; col < GameConfig::BOARD_WIDTH; ++col) {
			if (col != hole1 && col != hole2) 
			    grid[row][col] = GameConfig::GARBAGE_CELL;
            else
                grid[row][col] = 0;
		}
	}
    return true;
}

void Board::drawBorders(int leftX, int topY) const {
    for (int r = 0; r < GameConfig::BOARD_HEIGHT; ++r) {
        gotoxy(leftX - 1, topY + r);
        std::cout << '|';

        gotoxy(leftX + GameConfig::BOARD_WIDTH, topY + r);
        std::cout << '|';
    }

    gotoxy(leftX - 1, topY + GameConfig::BOARD_HEIGHT);
    for (int c = 0; c <= GameConfig::BOARD_WIDTH + 1; ++c) {
        std::cout << '-';
    }
}

void Board::draw(int leftX, int topY, bool useColor) const {
    for (int r = 0; r < GameConfig::BOARD_HEIGHT; ++r) {
        for (int c = 0; c < GameConfig::BOARD_WIDTH; ++c) {
            gotoxy(leftX + c, topY + r);
            if (grid[r][c] == GameConfig::EMPTY_CELL) {
                if (useColor) {
                    resetTextColor();
                }
                std::cout << ' ';
            }
            else if (grid[r][c] == GameConfig::GARBAGE_CELL) {
                if (useColor) {
                    setTextColor(GameConfig::COLOR_GARBAGE);
                }
                std::cout << '%';
            }
            else {
                if (useColor) {
                    setTextColor(Tetromino::getColorForType(static_cast<TetrominoType>(grid[r][c])));
                }
                std::cout << '#';
            }
        }
    }
    if (useColor) {
        resetTextColor();
    }
}