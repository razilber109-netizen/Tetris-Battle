#include "point.h"
#include "io_utils.h"
#include <iostream>

// Default constructor initializes an empty point at the origin.
Point::Point() : Point(0, 0, ' ') {
}

Point::Point(int _x, int _y, char _ch) : x(_x), y(_y), ch(_ch) {
}

// Updates both coordinates and the display character at once.
void Point::set(int _x, int _y, char _ch) {
    x = _x;
    y = _y;
    ch = _ch;
}

// Translates the point by the given delta in X and Y.
void Point::move(int dirX, int dirY) {
    x += dirX;
    y += dirY;
}

// Draws either customChar (when non-zero) or the stored character at (x, y).
void Point::draw(char customChar) {
    gotoxy(x, y);
    if (customChar != 0) {
        std::cout << customChar;
    } else {
        std::cout << ch;
    }
}

// Overwrites the point's screen position with a blank space.
void Point::erase() {
    gotoxy(x, y);
    std::cout << ' ';
}