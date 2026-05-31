#pragma once
#include <string>
#include "console.h"

struct Monster {
    std::string name;
    char symbol;
    Color color;
    int x, y;
    int hp, maxHp;
    int attack;
    int defense;
    int expValue;
    bool alive;
    
    Monster(std::string n, char s, Color c, int h, int a, int d, int e);
    void takeDamage(int dmg);
};