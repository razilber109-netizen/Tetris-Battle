#include "pch.h"
#include <cstdio>
#include <gtest/gtest.h>
#include "../Board.h"
#include "../ComputerPlayer.h"
#include "../GameConfig.h"
#include "../io_utils.h"
#include "../PieceSequence.h"
#include "../Player.h"
#include "../ReplayManager.h"
#include "../ReplayPlayer.h"
#include "../RunConfig.h"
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

TEST(RunConfigTests, ParseCommandLineArgsHandlesValidAndInvalidCombinations)
{
	RunConfig config;
	std::string error;

	char exe[] = "tetris";
	char flagPath[] = "-path";
	char flagLoad[] = "-load";
	char flagSave[] = "-save";
	char flagSilent[] = "-silent";
	char flagUnknown[] = "-foo";
	char folderTest1[] = "test1";
	char folderOutDir[] = "out_dir/";

	// No args -> NORMAL mode with default "." folder.
	char* normalArgs[] = { exe };
	ASSERT_TRUE(parseCommandLineArgs(1, normalArgs, config, error));
	EXPECT_EQ(config.mode, RunMode::NORMAL);
	EXPECT_EQ(config.folderPath, ".");
	EXPECT_FALSE(config.silent);

	// -path test1 -load -silent
	char* loadSilentArgs[] = { exe, flagPath, folderTest1, flagLoad, flagSilent };
	ASSERT_TRUE(parseCommandLineArgs(5, loadSilentArgs, config, error));
	EXPECT_EQ(config.mode, RunMode::LOAD);
	EXPECT_EQ(config.folderPath, "test1");
	EXPECT_TRUE(config.silent);
	EXPECT_EQ(config.buildFilePath("pieces.seq"), "test1/pieces.seq");

	// -save -path out_dir/
	char* saveArgs[] = { exe, flagSave, flagPath, folderOutDir };
	ASSERT_TRUE(parseCommandLineArgs(4, saveArgs, config, error));
	EXPECT_EQ(config.mode, RunMode::SAVE);
	EXPECT_EQ(config.buildFilePath("a.moves"), "out_dir/a.moves");

	// Invalid: -silent without -load
	char* silentOnlyArgs[] = { exe, flagSilent };
	EXPECT_FALSE(parseCommandLineArgs(2, silentOnlyArgs, config, error));
	EXPECT_FALSE(error.empty());

	// Invalid: -load and -save together
	char* bothModesArgs[] = { exe, flagLoad, flagSave };
	EXPECT_FALSE(parseCommandLineArgs(3, bothModesArgs, config, error));
	EXPECT_FALSE(error.empty());

	// Invalid: -path without folder argument
	char* missingPathArgs[] = { exe, flagPath };
	EXPECT_FALSE(parseCommandLineArgs(2, missingPathArgs, config, error));
	EXPECT_FALSE(error.empty());

	// Invalid: unknown flag
	char* unknownArgs[] = { exe, flagUnknown };
	EXPECT_FALSE(parseCommandLineArgs(2, unknownArgs, config, error));
	EXPECT_FALSE(error.empty());
}

TEST(BoardTests, GetHighestOccupiedHeightAndDeterministicGarbageGaps)
{
	Board board;
	EXPECT_EQ(board.getHighestOccupiedHeight(), 0);

	board.lockPiece(Tetromino(TetrominoType::O, 4, BOARD_HEIGHT - 2));
	EXPECT_EQ(board.getHighestOccupiedHeight(), 2);

	board.lockPiece(Tetromino(TetrominoType::O, 4, 0));
	EXPECT_EQ(board.getHighestOccupiedHeight(), BOARD_HEIGHT);

	Board garbageBoard;
	ASSERT_TRUE(garbageBoard.addGarbageLines(2, 1, 8));
	for (int row = BOARD_HEIGHT - 2; row < BOARD_HEIGHT; ++row)
	{
		for (int col = 0; col < BOARD_WIDTH; ++col)
		{
			if (col == 1 || col == 8)
			{
				EXPECT_EQ(garbageBoard.getCell(row, col), EMPTY_CELL);
			}
			else
			{
				EXPECT_EQ(garbageBoard.getCell(row, col), GARBAGE_CELL);
			}
		}
	}
}

TEST(ReplayManagerTests, SaveLoadRoundTripAndResultDiffComparison)
{
	ReplayManager writer;
	writer.recordMove(true, 0, MoveAction::LEFT);
	writer.recordMove(true, 4, MoveAction::HARD_DROP);
	writer.recordMove(false, 2, MoveAction::ROTATE_CW);
	writer.recordMove(false, 5, MoveAction::SOFT_DROP);
	writer.recordGarbageGaps(2, 7);

	const std::vector<SpawnedPiece> pieces = {
		{ TetrominoType::T, 4 },
		{ TetrominoType::DRILL, 2 }
	};
	const MatchResult expectedResult = { "A", 42, 6, 420, 20, 180 };

	RunConfig config;
	config.folderPath = ".";
	std::string error;
	ASSERT_TRUE(writer.saveAll(config, pieces, expectedResult, error)) << error;

	ReplayManager reader;
	std::vector<SpawnedPiece> loadedPieces;
	ASSERT_TRUE(reader.loadAll(config, loadedPieces, error)) << error;

	ASSERT_EQ(loadedPieces.size(), pieces.size());
	EXPECT_EQ(loadedPieces[0].type, TetrominoType::T);
	EXPECT_EQ(loadedPieces[0].spawnX, 4);
	EXPECT_EQ(loadedPieces[1].type, TetrominoType::DRILL);
	EXPECT_EQ(loadedPieces[1].spawnX, 2);

	int hole1 = -1;
	int hole2 = -1;
	ASSERT_TRUE(reader.getNextGarbageGaps(hole1, hole2));
	EXPECT_EQ(hole1, 2);
	EXPECT_EQ(hole2, 7);
	EXPECT_FALSE(reader.getNextGarbageGaps(hole1, hole2));

	ASSERT_EQ(reader.getPlayerAMoves().size(), 2u);
	EXPECT_EQ(reader.getPlayerAMoves()[0].cycle, 0);
	EXPECT_EQ(reader.getPlayerAMoves()[0].action, MoveAction::LEFT);
	EXPECT_EQ(reader.getPlayerAMoves()[1].cycle, 4);
	EXPECT_EQ(reader.getPlayerAMoves()[1].action, MoveAction::HARD_DROP);

	ASSERT_EQ(reader.getPlayerBMoves().size(), 2u);
	EXPECT_EQ(reader.getPlayerBMoves()[0].cycle, 2);
	EXPECT_EQ(reader.getPlayerBMoves()[0].action, MoveAction::ROTATE_CW);
	EXPECT_EQ(reader.getPlayerBMoves()[1].cycle, 5);
	EXPECT_EQ(reader.getPlayerBMoves()[1].action, MoveAction::SOFT_DROP);

	const MatchResult& loadedResult = reader.getExpectedResult();
	EXPECT_EQ(loadedResult.winner, expectedResult.winner);
	EXPECT_EQ(loadedResult.endCycle, expectedResult.endCycle);
	EXPECT_EQ(loadedResult.p1Height, expectedResult.p1Height);
	EXPECT_EQ(loadedResult.p1Score, expectedResult.p1Score);
	EXPECT_EQ(loadedResult.p2Height, expectedResult.p2Height);
	EXPECT_EQ(loadedResult.p2Score, expectedResult.p2Score);

	std::string diff;
	EXPECT_TRUE(ReplayManager::compareResults(expectedResult, loadedResult, diff));
	EXPECT_TRUE(diff.empty());

	MatchResult differentWinner = expectedResult;
	differentWinner.winner = "B";
	EXPECT_FALSE(ReplayManager::compareResults(expectedResult, differentWinner, diff));
	EXPECT_FALSE(diff.empty());

	MatchResult differentScore = expectedResult;
	differentScore.p1Score = 999;
	EXPECT_FALSE(ReplayManager::compareResults(expectedResult, differentScore, diff));
	EXPECT_FALSE(diff.empty());

	std::remove("pieces.seq");
	std::remove("a.moves");
	std::remove("b.moves");
	std::remove("expected.result");
}

TEST(ReplayPlayerTests, ReplaysRecordedMovesDeterministicallyInSilentMode)
{
	setSilentMode(true);

	PieceSequence sequence;
	sequence.loadFixedSequence({
		{ TetrominoType::O, 4 },
		{ TetrominoType::LASER, 4 },
		{ TetrominoType::O, 4 }
	});

	const std::vector<MoveRecord> moves = {
		{ 0, MoveAction::LEFT },
		{ 0, MoveAction::LEFT },
		{ 1, MoveAction::HARD_DROP },
		{ 2, MoveAction::HARD_DROP }
	};

	ReplayPlayer player(PLAYER1_X, BOARDS_Y, sequence, moves, "PLAYER A");
	player.init();

	EXPECT_FALSE(player.handleKeyPress('d'));

	for (int cycle = 0; cycle <= 2; ++cycle)
	{
		while (player.hasPendingCycleAction(cycle))
		{
			player.executePendingCycleAction(cycle);
		}
	}

	EXPECT_EQ(player.getScore(), 2 * SCORE_HARD_DROP + SCORE_SINGLE);
	EXPECT_EQ(player.getLinesCleared(), 1);
	EXPECT_EQ(player.getBoardHeight(), 1);

	setSilentMode(false);
}
