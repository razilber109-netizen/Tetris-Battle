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
	const Tetromino blockAboveLines(TetrominoType::T, 0, BOARD_HEIGHT - 4);
	board.lockPiece(blockAboveLines);

	for (int x = 0; x < BOARD_WIDTH; x += 2)
	{
		board.lockPiece(Tetromino(TetrominoType::O, x, BOARD_HEIGHT - 2));
	}

	EXPECT_EQ(board.clearFullLines(), 2);
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 1, 0), EMPTY_CELL);
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 2, 0), (int)TetrominoType::T);
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 1, 1), (int)TetrominoType::T);
}

TEST(PlayerTests, HardDropAcceptsKeyAndAddsConfiguredScore)
{
	const char keys[NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
	PieceSequence sequence;
	Player player(PLAYER1_X, BOARDS_Y, keys, sequence);

	player.init();

	int cleared = -1;
	ASSERT_TRUE(player.handleKeyPress('x', &cleared));
	EXPECT_EQ(cleared, 0);
	EXPECT_EQ(player.getScore(), SCORE_HARD_DROP);
	EXPECT_EQ(player.getLinesCleared(), 0);
}

TEST(PlayerTests, HandleKeyPressSafelyIgnoresNegativeExtendedChars)
{
	const char keys[NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
	PieceSequence sequence;
	Player player(PLAYER1_X, BOARDS_Y, keys, sequence);

	player.init();

	int cleared = -1;
	EXPECT_FALSE(player.handleKeyPress((char)0xE0, &cleared));
	EXPECT_EQ(cleared, 0);
	EXPECT_FALSE(player.handleKeyPress((char)-10, &cleared));
	EXPECT_EQ(cleared, 0);
}

TEST(BoardTests, AddGarbageLinesCreatesTwoHolesPerRowAndDetectsOverflow)
{
	Board board;
	ASSERT_TRUE(board.addGarbageLines(2));

	for (int row = BOARD_HEIGHT - 2; row < BOARD_HEIGHT; ++row)
	{
		int emptyCount = 0;
		int garbageCount = 0;
		for (int col = 0; col < BOARD_WIDTH; ++col)
		{
			const int cell = board.getCell(row, col);
			if (cell == EMPTY_CELL) ++emptyCount;
			if (cell == GARBAGE_CELL) ++garbageCount;
		}
		EXPECT_EQ(emptyCount, 2);
		EXPECT_EQ(garbageCount, BOARD_WIDTH - 2);
	}

	board.lockPiece(Tetromino(TetrominoType::O, 4, 0));
	EXPECT_FALSE(board.addGarbageLines(1));
}

TEST(PlayerTests, ReceiveGarbageLinesSetsGameOverOnOverflow)
{
	const char keys[NUM_KEYS] = { 'a', 'd', 'w', 'q', 's', 'x' };
	PieceSequence sequence;
	Player player(PLAYER1_X, BOARDS_Y, keys, sequence);

	player.init();
	player.receiveGarbageLines(2);
	EXPECT_FALSE(player.isGameOver());

	player.receiveGarbageLines(BOARD_HEIGHT);
	EXPECT_TRUE(player.isGameOver());
}
