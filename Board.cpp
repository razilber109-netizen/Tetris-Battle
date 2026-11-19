#include <iostream>
#include "Board.h"

void Board::clear() {
    for (int i = 0; i < GameConfig::BOARD_HEIGHT; i++) {
        for (int j = 0; j < GameConfig::BOARD_WIDTH; j++) {
            grid[i][j] = 0;
        }
    }
}


bool Board::isValidPosition(const Tetromino& piece, int offsetX, int offsetY) const {
    for (int row = 0; row < GameConfig::PIECE_MATRIX_SIZE; ++row) {
        for (int col = 0; col < GameConfig::PIECE_MATRIX_SIZE; ++col) {
            if (piece.getCell(row, col) != 0) {
                int boardX = piece.getX() + col + offsetX;
                int boardY = piece.getY() + row + offsetY;
                if (boardX < 0 || boardX >= GameConfig::BOARD_WIDTH || boardY < 0 || boardY >= GameConfig::BOARD_HEIGHT)
                    return false;
				if (grid[boardY][boardX] != 0)
					return false;
            }
        }
    }
	return true;
}

void Board::lockPiece(const Tetromino& piece) {
    for (int row = 0; row < GameConfig::PIECE_MATRIX_SIZE; ++row) {
        for (int col = 0; col < GameConfig::PIECE_MATRIX_SIZE; ++col) {
            if (piece.getCell(row, col) != 0) {
                int boardX = piece.getX() + col;
                int boardY = piece.getY() + row;
                if (boardX >= 0 && boardX < GameConfig::BOARD_WIDTH && boardY >= 0 && boardY < GameConfig::BOARD_HEIGHT)
                    grid[boardY][boardX] = piece.getType();
            }
        }
    }
}
    


int Board::clearFullLines() {
	int linesCleared = 0;
    int writeRow = GameConfig::BOARD_HEIGHT - 1;
	bool isFullLine;
    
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
    // מימוש הוספת שורות זבל
}