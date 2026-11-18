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
    // מימוש מחיקת שורות מלאות
}

bool Board::addGarbageLines(int count) {
    // מימוש הוספת שורות זבל
}