#pragma once
#include <vector>
#include "items.h"

enum Direction { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

struct Player {
    int x, y;
    int hp, maxHp;
    int attack;
    int defense;
    int exp, level;
    int gold;
    int hunger;
    int floor;
    std::vector<Item> inventory;
    Item* weapon;
    Item* armor;
    Direction facing;
    int extraMoves;
    
    // Активные эффекты
    int poisonTurns;
    int strengthTurns;
    int strengthBonus;
    int speedTurns;      // ← НОВОЕ: зелье скорости
    
    Player();
    void heal(int amount);
    void takeDamage(int dmg);
    void gainExp(int e);
    void starve();
    bool isAlive() const;
    void processEffects();
};