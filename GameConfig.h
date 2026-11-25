#ifndef TETRIS_BATTLE_GAMECONFIG_H
    #define TETRIS_BATTLE_GAMECONFIG_H

    class GameConfig {
    public:
        // Console dimensions
        static constexpr int SCREEN_WIDTH = 80;
        static constexpr int SCREEN_HEIGHT = 25;

        // Board dimensions
        static constexpr int BOARD_WIDTH = 10;
        static constexpr int BOARD_HEIGHT = 20;

        // Piece & cell values
        static constexpr int PIECE_SIZE = 4;
        static constexpr int EMPTY_CELL = 0;
        static constexpr int GARBAGE_CELL = 8;

        // Scoring
        static constexpr int SCORE_SINGLE = 100;
        static constexpr int SCORE_DOUBLE = 300;
        static constexpr int SCORE_TRIPLE = 500;
        static constexpr int SCORE_TETRIS = 800;
        static constexpr int SCORE_HARD_DROP = 20;

        // Garbage lines sent by lines cleared
        static constexpr int GARBAGE_SINGLE = 0;
        static constexpr int GARBAGE_DOUBLE = 1;
        static constexpr int GARBAGE_TRIPLE = 2;
        static constexpr int GARBAGE_TETRIS = 4;
    };

#endif //TETRIS_BATTLE_GAMECONFIG_H