#pragma once

// Console screen dimensions required by the assignment.
constexpr int SCREEN_WIDTH = 80;
constexpr int SCREEN_HEIGHT = 25;

// Game board dimensions.
constexpr int BOARD_WIDTH = 10;
constexpr int BOARD_HEIGHT = 20;

// Board positions on the console screen (centered on 80x25 with side panels).
constexpr int PLAYER1_X = 8;  // Left board starting column (borders: 7..18).
constexpr int PLAYER2_X = 44; // Right board starting column (borders: 43..54).
constexpr int BOARDS_Y = 2;   // Starting row for both boards (bottom border: 22).

// Active piece spawn coordinates inside a board.
constexpr int SPAWN_X = 4;
constexpr int SPAWN_Y = 0;

// Side info panel layout relative to each board's (boardLeftX, boardTopY).
constexpr int PANEL_OFFSET_X = BOARD_WIDTH + 3;      // 2-space gap after the right board wall.
constexpr int PANEL_INNER_WIDTH = 14;                // Inner width between '|' walls (total width = 16).
constexpr int PANEL_HEIGHT = 12;                     // Total panel height including top/bottom borders.
constexpr int PREVIEW_OFFSET_X = PANEL_OFFSET_X + 6; // Centers a 4-wide piece inside the panel.
constexpr int PREVIEW_OFFSET_Y = 8;                  // Row offset inside the panel below "NEXT:".

// Timing and game speed in milliseconds.
constexpr int SLEEP_MS = 50;       // Delay between keyboard checks.
constexpr int TICKS_PER_STEP = 6;  // Ticks between automatic downward moves.
constexpr int FAST_SLEEP_MS = 25;  // Game-loop interval for about 4x speed.
constexpr int FAST_TICKS_PER_STEP = 3; // Gravity interval for about 4x speed.
constexpr int FASTEST_SLEEP_MS = 12; // Game-loop interval for approximately 8x speed.
constexpr int FASTEST_TICKS_PER_STEP = 3; // Gravity interval for approximately 8x speed.

// Piece and cell values.
constexpr int EMPTY_CELL = 0;
constexpr int GARBAGE_CELL = 8;
constexpr int DRILL_CELL = 9;
constexpr int LASER_CELL = 10;

constexpr char DRILL_CHAR = 'V';
constexpr char LASER_CHAR = '*';

// Special block spawn probabilities (in percent, 0..100).
constexpr int DRILL_PROBABILITY = 4;
constexpr int LASER_PROBABILITY = 6;

// Windows console colors (SetConsoleTextAttribute).
constexpr int COLOR_DEFAULT = 7;   // Light gray (default).
constexpr int COLOR_I       = 11;  // Bright cyan.
constexpr int COLOR_O       = 14;  // Yellow.
constexpr int COLOR_T       = 13;  // Magenta.
constexpr int COLOR_S       = 10;  // Bright green.
constexpr int COLOR_Z       = 12;  // Bright red.
constexpr int COLOR_J       = 9;   // Bright blue.
constexpr int COLOR_L       = 6;   // Dark yellow.
constexpr int COLOR_GARBAGE = 8;   // Dark gray.
constexpr int COLOR_DRILL = 15;    // Bright white.
constexpr int COLOR_LASER = 5;     // Purple.

// Score values.
constexpr int SCORE_SINGLE = 100;
constexpr int SCORE_DOUBLE = 300;
constexpr int SCORE_TRIPLE = 500;
constexpr int SCORE_TETRIS = 800;
constexpr int SCORE_HARD_DROP = 20;

// Garbage lines sent to the opponent based on the number of cleared lines.
constexpr int GARBAGE_SINGLE = 0;
constexpr int GARBAGE_DOUBLE = 1;
constexpr int GARBAGE_TRIPLE = 2;
constexpr int GARBAGE_TETRIS = 4;
