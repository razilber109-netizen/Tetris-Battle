#include "io_utils.h"
#include "GameConfig.h"
#include <iostream>
#include <windows.h>

// Flushes pending output before repositioning the Windows console cursor.
void gotoxy(int x, int y) {
    std::cout.flush();
    COORD coord;
    coord.X = (SHORT)x;
    coord.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

// Disables cursor visibility so screen redraws do not flicker.
void hideCursor() {
    HANDLE myconsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO CURSOR;
    CURSOR.dwSize = 1;
    CURSOR.bVisible = FALSE;
    SetConsoleCursorInfo(myconsole, &CURSOR);
}

// Clears the Windows console buffer.
void clear_screen() {
    system("cls");
}

// Flushes pending output and updates the console foreground color attribute.
void setTextColor(int color) {
    std::cout.flush();
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)color);
}

// Resets console text output back to the default color.
void resetTextColor() {
    setTextColor(COLOR_DEFAULT);
}
