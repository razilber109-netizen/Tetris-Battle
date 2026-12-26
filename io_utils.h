#pragma once

// Moves the console cursor to column x, row y (0-based).
void gotoxy(int x, int y);

// Hides the blinking console cursor during gameplay.
void hideCursor();

// Clears the entire console screen.
void clear_screen();

// Sets the active console text color using Windows console color codes.
void setTextColor(int color);

// Restores the console text color to the default gray.
void resetTextColor();

// Pauses execution for the specified duration in milliseconds.
void sleepMs(int ms);