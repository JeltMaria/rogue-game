#pragma once
#include <string>
#include "console.h"

enum ItemType { WEAPON, ARMOR, POTION, FOOD, SCROLL, GOLD, PERMANENT_BOOST };

enum PotionEffect { HEAL, POISON, STRENGTH, SPEED, UNKNOWN };

struct Item {
    std::string name;
    char symbol;
    Color color;
    ItemType type;
    int value;
    int quantity;
    int x, y;
    bool identified;
    PotionEffect effect;
    int duration;
    
    Item(std::string n, char s, Color c, ItemType t, int v, int q = 1, int px = 0, int py = 0);
    std::string displayName() const;
};
