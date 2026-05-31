#include "player.h"
#include <algorithm>

Player::Player() : x(0), y(0), hp(20), maxHp(20), attack(2), defense(0),
                   exp(0), level(1), gold(0), hunger(80), floor(1),
                   weapon(nullptr), armor(nullptr), facing(DIR_DOWN), extraMoves(1),
                   poisonTurns(0), strengthTurns(0), strengthBonus(0), speedTurns(0) {}

void Player::heal(int amount) {
    hp = std::min(maxHp, hp + amount);
}

void Player::takeDamage(int dmg) {
    int actual = std::max(1, dmg - defense - (armor ? armor->value : 0));
    hp -= actual;
}

void Player::gainExp(int e) {
    exp += e;
    int needed = level * 10;
    
    while (exp >= needed) {
        exp -= needed;
        level++;
        needed = level * 10;
        
        int attackBonus = 2 * (level - 1);
        attack += attackBonus;
        maxHp += 5;
        hp = maxHp;
    }
}

void Player::starve() {
    hunger -= 1;
    if (hunger <= 0) {
        hunger = 0;
        hp -= 1;
    }
}

bool Player::isAlive() const {
    return hp > 0;
}

void Player::processEffects() {
    if (poisonTurns > 0) {
        takeDamage(2);
        poisonTurns--;
    }
    
    if (strengthTurns > 0) {
        strengthTurns--;
        if (strengthTurns == 0) {
            strengthBonus = 0;
        }
    }
    
    if (speedTurns > 0) {
        speedTurns--;
    }
}