#ifndef TETRIS_BATTLE_GAMECONFIG_H
    #define TETRIS_BATTLE_GAMECONFIG_H

    class GameConfig {
    public:
        // מידות המסך בקונסולה (לפי דרישות התרגיל)
        static constexpr int SCREEN_WIDTH = 80;
        static constexpr int SCREEN_HEIGHT = 25;

        // מידות לוח המשחק
        static constexpr int BOARD_WIDTH = 10;
        static constexpr int BOARD_HEIGHT = 20;

        // מיקומי הלוחות במסך (מותאם למסך 80 עמודות כך שיהיה ממורכז ויפה)
        static constexpr int PLAYER1_X = 12; // עמודת ההתחלה של לוח שחקן 1 (שמאל)
        static constexpr int PLAYER2_X = 48; // עמודת ההתחלה של לוח שחקן 2 (ימין)
        static constexpr int BOARDS_Y = 2;  // שורת ההתחלה של שני הלוחות מלמעלה

        // זמנים ומהירות המשחק במילישניות
        static constexpr int SLEEP_MS = 50; // זמן המתנה בין בדיקות מקלדת (תגובתיות גבוהה)
        static constexpr int TICKS_PER_STEP = 6;  // כל כמה מחזורים החלק יורד שורה (6 * 50ms = 300ms)

        // גדלי חלקים ותאים
        static constexpr int PIECE_SIZE = 4;
        static constexpr int EMPTY_CELL = 0;
        static constexpr int GARBAGE_CELL = 8;

        // צבעי קונסולה של Windows (SetConsoleTextAttribute)
        static constexpr int COLOR_DEFAULT = 7;   // לבן/אפור בהיר (ברירת מחדל)
        static constexpr int COLOR_I       = 11;  // ציאן בהיר (Cyan)
        static constexpr int COLOR_O       = 14;  // צהוב בהיר (Yellow)
        static constexpr int COLOR_T       = 13;  // סגול / מג'נטה (Magenta)
        static constexpr int COLOR_S       = 10;  // ירוק בהיר (Green)
        static constexpr int COLOR_Z       = 12;  // אדום בהיר (Red)
        static constexpr int COLOR_J       = 9;   // כחול בהיר (Blue)
        static constexpr int COLOR_L       = 6;   // כתום / צהוב כהה (Orange/Dark Yellow)
        static constexpr int COLOR_GARBAGE = 8;   // אפור כהה (Dark Gray)

        // ניקוד (Scoring)
        static constexpr int SCORE_SINGLE = 100;
        static constexpr int SCORE_DOUBLE = 300;
        static constexpr int SCORE_TRIPLE = 500;
        static constexpr int SCORE_TETRIS = 800;
        static constexpr int SCORE_HARD_DROP = 20;

        // כמות שורות זבל שנשלחות ליריב לפי מספר שורות שנוקו
        static constexpr int GARBAGE_SINGLE = 0;
        static constexpr int GARBAGE_DOUBLE = 1;
        static constexpr int GARBAGE_TRIPLE = 2;
        static constexpr int GARBAGE_TETRIS = 4;
    };

#endif //TETRIS_BATTLE_GAMECONFIG_H