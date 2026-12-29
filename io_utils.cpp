#include "io_utils.h"
#include "GameConfig.h"
#include <cstdlib>
#include <iostream>
#include <windows.h>

static bool silentMode = false;

// Enables or disables silent mode (suppresses console output and delays during silent replay).
void setSilentMode(bool enabled) {
    silentMode = enabled;
}

// Returns true when silent mode is enabled.
bool isSilentMode() {
    return silentMode;
}

// Returns the cached handle to standard output (avoids calling GetStdHandle repeatedly).
static HANDLE getConsoleHandle() {
    static HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    return handle;
}

// Flushes pending output before repositioning the Windows console cursor.
void gotoxy(int x, int y) {
    if (silentMode) return;
    std::cout.flush();
    COORD coord;
    coord.X = static_cast<SHORT>(x);
    coord.Y = static_cast<SHORT>(y);
    SetConsoleCursorPosition(getConsoleHandle(), coord);
}

// Disables cursor visibility so screen redraws do not flicker.
void hideCursor() {
    if (silentMode) return;
    CONSOLE_CURSOR_INFO cursor;
    cursor.dwSize = 1;
    cursor.bVisible = FALSE;
    SetConsoleCursorInfo(getConsoleHandle(), &cursor);
}

// Clears the Windows console buffer.
void clear_screen() {
    if (silentMode) return;
    std::system("cls");
}

// Flushes pending output and updates the console foreground color attribute.
void setTextColor(int color) {
    if (silentMode) return;
    std::cout.flush();
    SetConsoleTextAttribute(getConsoleHandle(), static_cast<WORD>(color));
}

// Resets console text output back to the default color.
void resetTextColor() {
    if (silentMode) return;
    setTextColor(COLOR_DEFAULT);
}

// Sleeps for the specified duration in milliseconds.
void sleepMs(int ms) {
    if (silentMode) return;
    if (ms > 0) {
        Sleep(static_cast<DWORD>(ms));
    }
}
