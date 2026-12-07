#include "pch.h"
#include <gtest/gtest.h>
#include "../Board.h"
#include "../GameConfig.h"
#include "../PieceSequence.h"
#include "../Player.h"
#include "../Tetromino.h"

TEST(TetrominoTests, RotateClockwiseAndCounterClockwiseRestoreCoordinates)
{
	Tetromino piece(TetrominoType::T, 4, 4);

	piece.rotateClockwise();

	EXPECT_EQ(piece.getPoint(0).getX(), 5);
	EXPECT_EQ(piece.getPoint(0).getY(), 3);
	EXPECT_EQ(piece.getPoint(1).getX(), 5);
	EXPECT_EQ(piece.getPoint(1).getY(), 4);
	EXPECT_EQ(piece.getPoint(2).getX(), 5);
	EXPECT_EQ(piece.getPoint(2).getY(), 5);
	EXPECT_EQ(piece.getPoint(3).getX(), 4);
	EXPECT_EQ(piece.getPoint(3).getY(), 4);

	piece.rotateCounterClockwise();

	EXPECT_EQ(piece.getPoint(0).getX(), 4);
	EXPECT_EQ(piece.getPoint(0).getY(), 4);
	EXPECT_EQ(piece.getPoint(1).getX(), 5);
	EXPECT_EQ(piece.getPoint(1).getY(), 4);
	EXPECT_EQ(piece.getPoint(2).getX(), 6);
	EXPECT_EQ(piece.getPoint(2).getY(), 4);
	EXPECT_EQ(piece.getPoint(3).getX(), 5);
	EXPECT_EQ(piece.getPoint(3).getY(), 5);
}

TEST(BoardTests, ClearFullLinesRemovesRowsAndCompactsBlocksAboveThem)
{
	Board board;
	const Tetromino blockAboveLines(TetrominoType::T, 0, GameConfig::BOARD_HEIGHT - 4);
	board.lockPiece(blockAboveLines);

	for (int x = 0; x < GameConfig::BOARD_WIDTH; x += 2)
	{
		board.lockPiece(Tetromino(TetrominoType::O, x, GameConfig::BOARD_HEIGHT - 2));
	}

	EXPECT_EQ(board.clearFullLines(), 2);
	EXPECT_EQ(board.getCell(GameConfig::BOARD_HEIGHT - 1, 0), GameConfig::EMPTY_CELL);
	EXPECT_EQ(board.getCell(GameConfig::BOARD_HEIGHT - 2, 0), static_cast<int>(TetrominoType::T));
	EXPECT_EQ(board.getCell(GameConfig::BOARD_HEIGHT - 1, 1), static_cast<int>(TetrominoType::T));
}

TEST(PlayerTests, HardDropAcceptsKeyAndAddsConfiguredScore)
{
	const char keys[Player::NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
	PieceSequence sequence;
	Player player(0, 0, keys, sequence);

	player.init();

	ASSERT_TRUE(player.handleKeyPress('x'));
	EXPECT_EQ(player.getScore(), GameConfig::SCORE_HARD_DROP);
	EXPECT_EQ(player.getLinesCleared(), 0);
}
