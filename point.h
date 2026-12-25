#pragma once

// Represents a single 2D coordinate and its display character.
class Point {
private:
    int x;
    int y;
    char ch;

public:
    Point();
    Point(int _x, int _y, char _ch = '#');

    // Getters and setters.
    int getX() const { return x; }
    int getY() const { return y; }
    char getChar() const { return ch; }

    void setX(int _x) { x = _x; }
    void setY(int _y) { y = _y; }
    void setChar(char _ch) { ch = _ch; }
    void set(int _x, int _y, char _ch = '#');

    // Offsets the point by (dirX, dirY).
    void move(int dirX, int dirY);

    // Draws the point's character (or customChar if provided) at (x, y).
    void draw(char customChar = 0) const;

    // Erases the point on screen by printing a space at (x, y).
    void erase() const;
};