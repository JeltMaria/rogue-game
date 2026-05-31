#include "console.h"
#include <iostream>
#include <conio.h> 

Console::Console() {
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    hInput = GetStdHandle(STD_INPUT_HANDLE);
    
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
    
    enableMouse();
}

void Console::enableMouse() {
    DWORD mode;
    GetConsoleMode(hInput, &mode);
    mode |= ENABLE_MOUSE_INPUT;
    mode &= ~ENABLE_QUICK_EDIT_MODE;
    SetConsoleMode(hInput, mode);
}

void Console::setColor(Color fg, Color bg) {
    SetConsoleTextAttribute(hConsole, fg + (bg << 4));
}

void Console::gotoxy(int x, int y) {
    COORD coord = {(short)x, (short)y};
    SetConsoleCursorPosition(hConsole, coord);
}

void Console::clear() {
    system("cls");
}

void Console::print(int x, int y, char c, Color color) {
    gotoxy(x, y);
    setColor(color);
    DWORD written;
    WriteConsoleA(hConsole, &c, 1, &written, NULL);
}

void Console::print(int x, int y, const std::string& s, Color color) {
    if (s.empty()) return;
    gotoxy(x, y);
    setColor(color);
    DWORD written;
    WriteConsoleA(hConsole, s.c_str(), (DWORD)s.length(), &written, NULL);
}

InputEvent Console::getInput() {
    InputEvent evt;
    
    DWORD events;
    INPUT_RECORD record;
    
    if (PeekConsoleInput(hInput, &record, 1, &events) && events > 0) {
        ReadConsoleInput(hInput, &record, 1, &events);
        
        if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
            evt.isKey = true;
            evt.key = record.Event.KeyEvent.uChar.AsciiChar;
            if (evt.key == 0) {
                WORD vk = record.Event.KeyEvent.wVirtualKeyCode;
                switch (vk) {
                    case VK_UP:    evt.key = 72; break;
                    case VK_DOWN:  evt.key = 80; break;
                    case VK_LEFT:  evt.key = 75; break;
                    case VK_RIGHT: evt.key = 77; break;
                }
            }
        }
        else if (record.EventType == MOUSE_EVENT) {
            evt.mouseX = record.Event.MouseEvent.dwMousePosition.X;
            evt.mouseY = record.Event.MouseEvent.dwMousePosition.Y;
            evt.mouseLeft = (record.Event.MouseEvent.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) != 0;
            evt.mouseRight = (record.Event.MouseEvent.dwButtonState & RIGHTMOST_BUTTON_PRESSED) != 0;
            evt.mouseMoved = (record.Event.MouseEvent.dwEventFlags & MOUSE_MOVED) != 0;
        }
    }
    
    return evt;
}

char Console::getKey() {
    if (_kbhit()) return _getch();
    return 0;
}

void Console::waitKey() {
    while (!_kbhit()) Sleep(50);
    _getch();
}