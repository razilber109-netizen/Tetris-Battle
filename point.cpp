#include "Point.h"
#include "io_utils.h"
#include <iostream>

Point::Point() : Point(0, 0, ' ') {
}


Point::Point(int _x, int _y, char _ch) : x(_x), y(_y), ch(_ch) {

}

void Point::set(int _x, int _y, char _ch) {
    x = _x;
    y = _y;
    ch = _ch;
}

void Point::move(int dirX, int dirY) {
    x += dirX;
    y += dirY;
}

void Point::draw(char customChar) const {
    gotoxy(x, y);
    if (customChar != 0) {
        std::cout << customChar;
    } else {
        std::cout << ch;
    }
}

void Point::erase() const {
    gotoxy(x, y);
    std::cout << ' ';
}