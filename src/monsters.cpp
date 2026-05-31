#include "monsters.h"
#include <algorithm>

Monster::Monster(std::string n, char s, Color c, int h, int a, int d, int e)
    : name(n), symbol(s), color(c), x(0), y(0), hp(h), maxHp(h), attack(a), defense(d), expValue(e), alive(true) {}

void Monster::takeDamage(int dmg) {
    hp -= std::max(1, dmg - defense);
    if (hp <= 0) alive = false;
}