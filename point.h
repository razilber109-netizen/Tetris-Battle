#pragma once

class Point {
private:
    int x;
    int y;
    char ch;

public:
    Point();

    Point(int _x, int _y, char _ch = '#');

    // Getters & Setters
    int getX() const { return x; }
    int getY() const { return y; }
    char getChar() const { return ch; }

    void setX(int _x) { x = _x; }
    void setY(int _y) { y = _y; }
    void setChar(char _ch) { ch = _ch; }
    void set(int _x, int _y, char _ch = '#');


    void move(int dirX, int dirY);
    void draw(char customChar = 0) const;
    void erase() const;
};