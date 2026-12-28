#include "pch.h"
#include <gtest/gtest.h>
#include "../Board.h"
#include "../ComputerPlayer.h"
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
	// Laser increments linesClearedCount and awards SCORE_SINGLE on lock, but returns 0 (no garbage sent).
	EXPECT_EQ(cleared, 0);
	int linesCleared = player.getLinesCleared();
	EXPECT_TRUE(linesCleared == 0 || linesCleared == 1);
	EXPECT_EQ(player.getScore(), SCORE_HARD_DROP + (linesCleared == 1 ? SCORE_SINGLE : 0));
}

TEST(BoardTests, AddGarbageLinesCreatesTwoHolesPerRowAndDetectsOverflow)
{
	Board board;
	ASSERT_TRUE(board.addGarbageLines(2));

	int prevHoleCols[2] = { -1, -1 };
	for (int row = BOARD_HEIGHT - 2; row < BOARD_HEIGHT; ++row)
	{
		int emptyCount = 0;
		int garbageCount = 0;
		int holeCols[2] = { -1, -1 };
		for (int col = 0; col < BOARD_WIDTH; ++col)
		{
			const int cell = board.getCell(row, col);
			if (cell == EMPTY_CELL)
			{
				if (emptyCount < 2) holeCols[emptyCount] = col;
				++emptyCount;
			}
			if (cell == GARBAGE_CELL) ++garbageCount;
		}
		EXPECT_EQ(emptyCount, 2);
		EXPECT_EQ(garbageCount, BOARD_WIDTH - 2);
		if (row == BOARD_HEIGHT - 2)
		{
			prevHoleCols[0] = holeCols[0];
			prevHoleCols[1] = holeCols[1];
		}
		else
		{
			EXPECT_EQ(holeCols[0], prevHoleCols[0]);
			EXPECT_EQ(holeCols[1], prevHoleCols[1]);
		}
	}

	board.lockPiece(Tetromino(TetrominoType::O, 4, 0));
	EXPECT_FALSE(board.addGarbageLines(1));
}

TEST(TetrominoTests, FactoryCreatesPolymorphicSpecialPieces)
{
	Tetromino* drill = createTetromino(TetrominoType::DRILL, 4, 2);
	ASSERT_NE(drill, nullptr);
	EXPECT_TRUE(drill->canDrill());
	delete drill;

	Tetromino* laser = createTetromino(TetrominoType::LASER, 3, 5);
	ASSERT_NE(laser, nullptr);
	EXPECT_TRUE(laser->clearsRowOnLock());
	delete laser;
}

TEST(SpecialPieceTests, DrillPieceHooksRotationLockAndClone)
{
	DrillPiece drill(4, 2);
	EXPECT_EQ(drill.getBlockCount(), 1);
	EXPECT_TRUE(drill.canDrill());
	EXPECT_FALSE(drill.isDrilling());
	EXPECT_TRUE(drill.canMoveSideways());
	EXPECT_FALSE(drill.canRotate());

	drill.rotateClockwise();
	drill.rotateCounterClockwise();
	EXPECT_EQ(drill.getPoint(0).getX(), 4);
	EXPECT_EQ(drill.getPoint(0).getY(), 2);

	drill.startDrilling();
	EXPECT_TRUE(drill.isDrilling());
	EXPECT_FALSE(drill.canMoveSideways());

	Tetromino* copy = drill.clone();
	ASSERT_NE(copy, nullptr);
	EXPECT_TRUE(copy->canDrill());
	EXPECT_TRUE(copy->isDrilling());
	EXPECT_FALSE(copy->canMoveSideways());
	EXPECT_EQ(copy->getPoint(0).getX(), 4);
	EXPECT_EQ(copy->getPoint(0).getY(), 2);
	delete copy;
}

TEST(SpecialPieceTests, LaserPieceHooksRotationAndClone)
{
	LaserPiece laser(3, 5);
	EXPECT_EQ(laser.getBlockCount(), 1);
	EXPECT_TRUE(laser.clearsRowOnLock());
	EXPECT_FALSE(laser.canDrill());
	EXPECT_FALSE(laser.canRotate());

	laser.rotateClockwise();
	EXPECT_EQ(laser.getPoint(0).getX(), 3);
	EXPECT_EQ(laser.getPoint(0).getY(), 5);

	Tetromino* copy = laser.clone();
	ASSERT_NE(copy, nullptr);
	EXPECT_TRUE(copy->clearsRowOnLock());
	EXPECT_FALSE(copy->canRotate());
	EXPECT_EQ(copy->getPoint(0).getX(), 3);
	EXPECT_EQ(copy->getPoint(0).getY(), 5);
	delete copy;
}

TEST(PieceSequenceTests, RepeatedLookupReturnsIdenticalPieceAndResetWorks)
{
	PieceSequence sequence;
	TetrominoType firstPass[10];

	for (std::size_t i = 0; i < 10; ++i)
	{
		firstPass[i] = sequence.getPieceAt(i);
		EXPECT_NE(firstPass[i], TetrominoType::NONE);
	}

	for (std::size_t i = 0; i < 10; ++i)
	{
		EXPECT_EQ(sequence.getPieceAt(i), firstPass[i]);
	}

	sequence.reset();
	EXPECT_NE(sequence.getPieceAt(0), TetrominoType::NONE);
}

TEST(BoardTests, ClearCellRemovesSingleCellAndClearRowShiftsUpperRowsDown)
{
	Board board;
	board.lockPiece(Tetromino(TetrominoType::O, 2, BOARD_HEIGHT - 2)); // Rows 18..19, cols 2..3
	board.lockPiece(Tetromino(TetrominoType::O, 0, 0));                // Rows 0..1, cols 0..1

	// Drill behavior: clearCell removes only the targeted block.
	board.clearCell(BOARD_HEIGHT - 1, 2);
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 1, 2), EMPTY_CELL);
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 1, 3), static_cast<int>(TetrominoType::O));
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 2, 2), static_cast<int>(TetrominoType::O));

	// Laser behavior: clearRow removes the row, shifts upper rows down by 1, and empties row 0.
	board.clearRow(BOARD_HEIGHT - 1);
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 1, 2), static_cast<int>(TetrominoType::O));
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 1, 3), static_cast<int>(TetrominoType::O));
	EXPECT_EQ(board.getCell(BOARD_HEIGHT - 2, 2), EMPTY_CELL);
	EXPECT_EQ(board.getCell(1, 0), static_cast<int>(TetrominoType::O));
	EXPECT_EQ(board.getCell(2, 0), static_cast<int>(TetrominoType::O));

	for (int col = 0; col < BOARD_WIDTH; ++col)
	{
		EXPECT_EQ(board.getCell(0, col), EMPTY_CELL);
	}
}

TEST(ComputerPlayerTests, EvaluateBoardPenalizesHolesAndRewardsClearedLines)
{
	Board flatBoard;
	flatBoard.lockPiece(Tetromino(TetrominoType::O, 0, BOARD_HEIGHT - 2));
	flatBoard.lockPiece(Tetromino(TetrominoType::O, 2, BOARD_HEIGHT - 2));

	// Create two covered holes while keeping the exact same column heights and bumpiness.
	Board boardWithHoles = flatBoard;
	boardWithHoles.clearCell(BOARD_HEIGHT - 1, 1);
	boardWithHoles.clearCell(BOARD_HEIGHT - 1, 2);

	const double flatScore = ComputerPlayer::evaluateBoard(flatBoard, 0);
	const double holesScore = ComputerPlayer::evaluateBoard(boardWithHoles, 0);
	const double clearedLinesScore = ComputerPlayer::evaluateBoard(flatBoard, 2);

	EXPECT_LT(holesScore, flatScore);
	EXPECT_GT(clearedLinesScore, flatScore);
}

TEST(ComputerPlayerTests, PlannedPlacementDoesNotHardDropImmediately)
{
	PieceSequence sequence;
	ComputerPlayer computer(PLAYER1_X, BOARDS_Y, sequence, Difficulty::BEST);
	computer.init();

	for (int tick = 0; tick < 100; ++tick)
	{
		computer.performTickAction();
	}

	EXPECT_EQ(computer.getScore(), 0);
}
