#include "io_utils.h"
#include "GameConfig.h"
#include <iostream>
#include <windows.h>
#include <process.h>

void gotoxy(int x, int y) {
    std::cout.flush();
    COORD coord;
    coord.X = static_cast<SHORT>(x);
    coord.Y = static_cast<SHORT>(y);
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void hideCursor() {
    HANDLE myconsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO CURSOR;
    CURSOR.dwSize = 1;
    CURSOR.bVisible = FALSE;
    SetConsoleCursorInfo(myconsole, &CURSOR);
}

void clear_screen() {
    system("cls");
}

void setTextColor(int color) {
    std::cout.flush();
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), static_cast<WORD>(color));
}

void resetTextColor() {
    setTextColor(GameConfig::COLOR_DEFAULT);
}
