#ifndef TETRIS_BATTLE_GAMECONFIG_H
    #define TETRIS_BATTLE_GAMECONFIG_H

    class GameConfig {
    public:
        // Console screen dimensions required by the assignment.
        static constexpr int SCREEN_WIDTH = 80;
        static constexpr int SCREEN_HEIGHT = 25;

        // Game board dimensions.
        static constexpr int BOARD_WIDTH = 10;
        static constexpr int BOARD_HEIGHT = 20;

        // Board positions on the console screen.
        static constexpr int PLAYER1_X = 12; // Left board starting column.
        static constexpr int PLAYER2_X = 48; // Right board starting column.
        static constexpr int BOARDS_Y = 2;  // Starting row for both boards.

        // Timing and game speed in milliseconds.
        static constexpr int SLEEP_MS = 50; // Delay between keyboard checks.
        static constexpr int TICKS_PER_STEP = 6;  // Ticks between automatic downward moves.

        // Piece and cell values.
        static constexpr int EMPTY_CELL = 0;
        static constexpr int GARBAGE_CELL = 8;

        // Windows console colors (SetConsoleTextAttribute).
        static constexpr int COLOR_DEFAULT = 7;   // Light gray (default).
        static constexpr int COLOR_I       = 11;  // Bright cyan.
        static constexpr int COLOR_O       = 14;  // Yellow.
        static constexpr int COLOR_T       = 13;  // Magenta.
        static constexpr int COLOR_S       = 10;  // Bright green.
        static constexpr int COLOR_Z       = 12;  // Bright red.
        static constexpr int COLOR_J       = 9;   // Bright blue.
        static constexpr int COLOR_L       = 6;   // Dark yellow.
        static constexpr int COLOR_GARBAGE = 8;   // Dark gray.

        // Score values.
        static constexpr int SCORE_SINGLE = 100;
        static constexpr int SCORE_DOUBLE = 300;
        static constexpr int SCORE_TRIPLE = 500;
        static constexpr int SCORE_TETRIS = 800;
        static constexpr int SCORE_HARD_DROP = 20;

        // Garbage lines sent to the opponent based on the number of cleared lines.
        static constexpr int GARBAGE_SINGLE = 0;
        static constexpr int GARBAGE_DOUBLE = 1;
        static constexpr int GARBAGE_TRIPLE = 2;
        static constexpr int GARBAGE_TETRIS = 4;
    };

#endif //TETRIS_BATTLE_GAMECONFIG_H