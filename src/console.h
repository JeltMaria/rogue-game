#pragma once
#include <string>
#include <windows.h>

enum Color {
    BLACK = 0, DARK_BLUE = 1, DARK_GREEN = 2, DARK_CYAN = 3,
    DARK_RED = 4, DARK_MAGENTA = 5, DARK_YELLOW = 6, GRAY = 7,
    DARK_GRAY = 8, BLUE = 9, GREEN = 10, CYAN = 11, RED = 12,
    MAGENTA = 13, YELLOW = 14, WHITE = 15
};

// Структура для события ввода
struct InputEvent {
    bool isKey;
    char key;
    int mouseX;
    int mouseY;
    bool mouseLeft;
    bool mouseRight;
    bool mouseMoved;
    
    InputEvent() : isKey(false), key(0), mouseX(0), mouseY(0), 
                   mouseLeft(false), mouseRight(false), mouseMoved(false) {}
};

class Console {
    HANDLE hConsole;
    HANDLE hInput;
public:
    Console();
    void setColor(Color fg, Color bg = BLACK);
    void gotoxy(int x, int y);
    void clear();
    void print(int x, int y, char c, Color color = GRAY);
    void print(int x, int y, const std::string& s, Color color = GRAY);
    
    // Старые методы
    char getKey();
    void waitKey();
    
    // Новые методы для мыши
    InputEvent getInput();
    void enableMouse();
};