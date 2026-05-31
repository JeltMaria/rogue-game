#include "game.h"
#include "player.h"  
#include <iostream>
#include <cstdio>
#include <cmath>
#include <conio.h>
#include <algorithm>

Game::Game() : running(true), gameOver(false), message("Welcome to the Dungeon!"), 
               messageColor(CYAN), lastMouseX(0), lastMouseY(0), inShop(false) {
    floors.push_back(std::make_unique<Floor>(1));
    // ← Инициализируем цвета зелий ПЕРЕД созданием этажей
    initializePotionColors();
    
    floors.push_back(std::make_unique<Floor>(1));
    // Безопасный старт
    auto safePos = floors[0]->randomSafeSpot();
    player.x = safePos.first;
    player.y = safePos.second;
    
    player.inventory.emplace_back("dagger", ')', YELLOW, WEAPON, 2);
    player.inventory.back().identified = true;
    
    player.inventory.emplace_back("ration of food", '%', DARK_YELLOW, FOOD, 100);
    player.inventory.back().identified = true;
    
    player.extraMoves = 1;
}
// ← НОВОЕ: случайное назначение цветов эффектам (один раз на забег)
void Game::initializePotionColors() {
    if (potionColorsInitialized) return;
    
    availablePotionColors = { RED, GREEN, BLUE, MAGENTA, CYAN, YELLOW };
    std::vector<PotionEffect> effects = { HEAL, POISON, STRENGTH, SPEED };
    
    // Свой shuffle через RandomGen (без std::shuffle)
    for (int i = (int)availablePotionColors.size() - 1; i > 0; i--) {
        int j = RandomGen::get().range(0, i);
        std::swap(availablePotionColors[i], availablePotionColors[j]);
    }
    
    for (size_t i = 0; i < effects.size() && i < availablePotionColors.size(); i++) {
        potionColorMap[availablePotionColors[i]] = effects[i];
    }
    
    potionColorsInitialized = true;
}

// ← НОВОЕ: получить цвет для эффекта (в рамках забега всегда одинаковый)
Color Game::getPotionColor(PotionEffect effect) {
    if (!potionColorsInitialized) {
        initializePotionColors();
    }
    
    // Ищем цвет по эффекту
    for (const auto& pair : potionColorMap) {
        if (pair.second == effect) {
            return pair.first;
        }
    }
    
    // Fallback — красный
    return RED;
}

// ← НОВОЕ: описание зелья по цвету
std::string Game::getPotionDescription(Color color) {
    switch (color) {
        case RED: return "red";
        case GREEN: return "green";
        case BLUE: return "blue";
        case MAGENTA: return "violet";
        case CYAN: return "cyan";
        case YELLOW: return "yellow";
        default: return "unknown";
    }
}
void Game::run() {
    Console console;
    console.clear();
    
    while (running && !gameOver) {
        updateFOV();
        render();
        processInput();
        
        if (!player.isAlive()) {
            gameOver = true;
            message = "YOU DIED. Permadeath activated.";
            messageColor = RED;
            deleteSave();
            render();
            console.waitKey();
        }
        
        if (player.floor > MAX_FLOORS) {
            gameOver = true;
            message = "VICTORY! You escaped the dungeon!";
            messageColor = GREEN;
            render();
            console.waitKey();
        }
    }
}

void Game::updateFOV() {
    auto& currentFloor = floors[player.floor - 1];
    
    for (auto& row : currentFloor->tiles)
        for (auto& t : row)
            t.visible = false;
    
    for (int angle = 0; angle < 360; angle += 5) {
        float rad = angle * 3.14159f / 180.0f;
        float dx = cos(rad), dy = sin(rad);
        float x = player.x + 0.5f, y = player.y + 0.5f;
        
        for (int step = 0; step < FOV_RADIUS; step++) {
            int ix = (int)x, iy = (int)y;
            if (ix < 0 || ix >= MAP_WIDTH || iy < 0 || iy >= MAP_HEIGHT) break;
            
            currentFloor->tiles[iy][ix].visible = true;
            currentFloor->tiles[iy][ix].explored = true;
            
            if (currentFloor->tiles[iy][ix].type == WALL) break;
            
            x += dx; y += dy;
        }
    }
}

Item* Game::findWeapon() {
    for (auto& item : player.inventory) {
        if (item.type == WEAPON) return &item;
    }
    return nullptr;
}

Item* Game::findArmor() {
    for (auto& item : player.inventory) {
        if (item.type == ARMOR) return &item;
    }
    return nullptr;
}

void Game::render() {
    Console console;
    console.gotoxy(0, 0);
    
    auto& currentFloor = floors[player.floor - 1];
    
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            bool drawn = false;
            char ch = ' ';
            Color col = BLACK;
            
            for (const auto& item : currentFloor->items) {
                if (item.x == x && item.y == y && currentFloor->tiles[y][x].visible) {
                    ch = item.symbol;
                    col = item.color;
                    drawn = true;
                    break;
                }
            }
            
            if (!drawn) {
                for (const auto& m : currentFloor->monsters) {
                    if (m.alive && m.x == x && m.y == y && currentFloor->tiles[y][x].visible) {
                        ch = m.symbol;
                        col = m.color;
                        drawn = true;
                        break;
                    }
                }
            }
            
            if (!drawn && x == player.x && y == player.y) {
                ch = '@';
                col = CYAN;
                drawn = true;
            }
            
            if (!drawn) {
                const auto& tile = currentFloor->tiles[y][x];
                if (tile.visible) {
                    switch (tile.type) {
                        case WALL: ch = '#'; col = DARK_GRAY; break;
                        case FLOOR: ch = '.'; col = GRAY; break;
                        case DOOR: ch = '+'; col = DARK_YELLOW; break;
                        case STAIRS_DOWN: ch = '>'; col = YELLOW; break;
                        case STAIRS_UP: ch = '<'; col = YELLOW; break;
                        case SHOP_FLOOR: ch = '='; col = DARK_YELLOW; break;
                        default: ch = ' '; col = BLACK;
                    }
                } else if (tile.explored) {
                    switch (tile.type) {
                        case WALL: ch = '#'; col = BLACK; break;
                        case FLOOR: ch = '.'; col = BLACK; break;
                        case SHOP_FLOOR: ch = '='; col = BLACK; break;
                        default: ch = ' '; col = BLACK;
                    }
                } else {
                    ch = ' ';
                    col = BLACK;
                }
            }
            
            console.print(x, y, ch, col);
        }
    }
    
    renderHUD();
    std::cout.flush();
}

void Game::renderHUD() {
    Console console;
    int panelX = MAP_WIDTH + 2;
    
    console.print(panelX, 0, "=== ROGUE-LIKE ===", YELLOW);
    
    std::string floorStr = std::string("Floor: ") + std::to_string(player.floor) + "/" + std::to_string(MAX_FLOORS);
    console.print(panelX, 2, floorStr, GRAY);
    
    std::string hpStr = std::string("HP: ") + std::to_string(player.hp) + "/" + std::to_string(player.maxHp);
    console.print(panelX, 3, hpStr, player.hp < player.maxHp / 3 ? RED : GREEN);
    
    int totalAtk = player.attack + player.strengthBonus;
    std::string atkStr = std::string("Atk: ") + std::to_string(totalAtk);
    if (player.strengthBonus > 0) atkStr += " (+" + std::to_string(player.strengthBonus) + ")";
    console.print(panelX, 4, atkStr, player.strengthBonus > 0 ? YELLOW : GRAY);
    
    Item* currentArmor = findArmor();
    int totalDef = player.defense + (currentArmor ? currentArmor->value : 0);
    std::string defStr = std::string("Def: ") + std::to_string(totalDef);
    console.print(panelX, 5, defStr, GRAY);
    
    std::string lvlStr = std::string("Lvl: ") + std::to_string(player.level) + " (" + std::to_string(player.exp) + "/" + std::to_string(player.level * 10) + "xp)";
    console.print(panelX, 6, lvlStr, GRAY);
    
    std::string goldStr = std::string("Gold: ") + std::to_string(player.gold);
    console.print(panelX, 7, goldStr, YELLOW);
    
    std::string hungerStr = "Hunger: ";
    if (player.hunger > 70) hungerStr += "Full";
    else if (player.hunger > 40) hungerStr += "Hungry";
    else if (player.hunger > 20) hungerStr += "Starving";
    else hungerStr += "CRITICAL";
    console.print(panelX, 8, hungerStr, player.hunger < 30 ? RED : DARK_YELLOW);
    
    if (player.poisonTurns > 0) {
        std::string poisonStr = std::string("POISONED: ") + std::to_string(player.poisonTurns) + " turns";
        console.print(panelX, 9, poisonStr, RED);
    } else if (player.strengthTurns > 0) {
        std::string strStr = std::string("STRENGTH: ") + std::to_string(player.strengthTurns) + " turns";
        console.print(panelX, 9, strStr, YELLOW);
    } else if (player.speedTurns > 0) {
        std::string spdStr = std::string("SPEED: ") + std::to_string(player.speedTurns) + " turns";
        console.print(panelX, 9, spdStr, MAGENTA);
    }
    
    Item* currentWeapon = findWeapon();
    std::string weaponStr = std::string("Weapon: ") + (currentWeapon ? currentWeapon->name : "fists");
    console.print(panelX, 11, weaponStr, GRAY);
    
    std::string armorStr = std::string("Armor: ") + (currentArmor ? currentArmor->name : "none");
    console.print(panelX, 12, armorStr, GRAY);
    
    std::string dirStr = "Facing: ";
    switch (player.facing) {
        case DIR_UP: dirStr += "UP (^)"; break;
        case DIR_DOWN: dirStr += "DOWN (v)"; break;
        case DIR_LEFT: dirStr += "LEFT (<)"; break;
        case DIR_RIGHT: dirStr += "RIGHT (>)"; break;
    }
    console.print(panelX, 14, dirStr, DARK_CYAN);
    
    console.print(panelX, 16, "Controls:", DARK_CYAN);
    console.print(panelX, 17, "WASD - Move", GRAY);
    console.print(panelX, 18, "F - Shoot arrow", GRAY);
    console.print(panelX, 19, "G - Get item", GRAY);
    console.print(panelX, 20, "U - Use item", GRAY);
    console.print(panelX, 21, "I - Inventory", GRAY);
    console.print(panelX, 22, "H - Help", GRAY);
    console.print(panelX, 23, "> - Descend stairs", GRAY);
    console.print(panelX, 24, "Q - Quit", GRAY);
    
    if (inShop) {
        console.print(panelX, 25, "SHOP: Press B to buy", YELLOW);
    }
    
    console.print(0, MAP_HEIGHT + 1, std::string(80, ' '), BLACK);
    console.print(0, MAP_HEIGHT + 1, message.empty() ? std::string(" ") : message, messageColor);
}

void Game::processInput() {
    Console console;
    InputEvent evt = console.getInput();
    
    if (!evt.isKey && !evt.mouseLeft && !evt.mouseRight && !evt.mouseMoved) {
        Sleep(50);
        return;
    }
    
    message = "";
    messageColor = GRAY;
    
    // Проверяем находимся ли в магазине
    auto& currentFloor = floors[player.floor - 1];
    if (currentFloor->hasShop && 
        abs(player.x - currentFloor->shopX) + abs(player.y - currentFloor->shopY) <= 2) {
        inShop = true;
    } else {
        inShop = false;
    }
    
    if (evt.isKey) {
        char key = evt.key;
        
        int dx = 0, dy = 0;
        bool moved = false;
        
        if (key == 72 || key == 'w' || key == 'W') { 
            dy = -1; player.facing = DIR_UP; moved = true; 
        }
        else if (key == 80 || key == 's' || key == 'S') { 
            dy = 1; player.facing = DIR_DOWN; moved = true; 
        }
        else if (key == 75 || key == 'a' || key == 'A') { 
            dx = -1; player.facing = DIR_LEFT; moved = true; 
        }
        else if (key == 77 || key == 'd' || key == 'D') { 
            dx = 1; player.facing = DIR_RIGHT; moved = true; 
        }
        else if (key == 'f' || key == 'F') { 
            shoot(); return; 
        }
        else if (key == 'g' || key == 'G') { 
            pickupItem(); return; 
        }
        else if (key == 'i' || key == 'I') { 
            showInventory(); return; 
        }
        else if (key == 'u' || key == 'U') { 
            useItem(); return; 
        }
        else if (key == 'h' || key == 'H') { 
            showHelp(); return; 
        }
        else if (key == 'b' || key == 'B') {  // ← Магазин
            if (inShop) {
                openShop();
                return;
            }
        }
        else if (key == '.' || key == '>') { 
            descendStairs(); return; 
        }
        else if (key == 'q' || key == 'Q') { 
            running = false; return; 
        }
        else { return; }
        
        if (moved && (dx != 0 || dy != 0)) {
            movePlayer(dx, dy);
            player.processEffects();
            
            // Зелье скорости: +1 ход
            int movesPerTurn = (player.speedTurns > 0) ? 3 : 2;
            
            if (player.extraMoves > 0) {
                player.extraMoves--;
                message = std::string("Quick move! ") + std::to_string(player.extraMoves + 1) + " moves left.";
                messageColor = CYAN;
            } else {
                player.extraMoves = movesPerTurn - 1;
                processMonsters();
                player.starve();
            }
        }
    }
    else {
        if (evt.mouseRight) {
            int dx = evt.mouseX - player.x;
            int dy = evt.mouseY - player.y;
            
            if (abs(dx) > abs(dy)) {
                player.facing = (dx > 0) ? DIR_RIGHT : DIR_LEFT;
            } else {
                player.facing = (dy > 0) ? DIR_DOWN : DIR_UP;
            }
            shoot();
        }
        
        if (evt.mouseLeft) {
            handleMouseClick(evt.mouseX, evt.mouseY);
        }
    }
}

void Game::movePlayer(int dx, int dy) {
    auto& currentFloor = floors[player.floor - 1];
    int newX = player.x + dx;
    int newY = player.y + dy;
    
    if (newX < 0 || newX >= MAP_WIDTH || newY < 0 || newY >= MAP_HEIGHT) return;
    
    auto& tile = currentFloor->tiles[newY][newX];
    
    // Враги не могут зайти в магазин
    for (auto& m : currentFloor->monsters) {
        if (m.alive && m.x == newX && m.y == newY) {
            Item* currentWeapon = findWeapon();
            int weaponDmg = currentWeapon ? currentWeapon->value : 0;
            int totalAtk = player.attack + player.strengthBonus + weaponDmg;
            int dmg = totalAtk + RandomGen::get().range(1, 3);
            m.takeDamage(dmg);
            message = std::string("You hit ") + m.name + " for " + std::to_string(dmg) + " damage!";
            messageColor = GREEN;
            
            if (!m.alive) {
                message = std::string("You killed the ") + m.name + "! +" + std::to_string(m.expValue) + "xp";
                messageColor = YELLOW;
                player.gainExp(m.expValue);
                tile.occupied = false;
            }
            return;
        }
    }
    
    if (tile.type == FLOOR || tile.type == STAIRS_DOWN || tile.type == STAIRS_UP || 
        tile.type == DOOR || tile.type == SHOP_FLOOR) {
        player.x = newX;
        player.y = newY;
    }
}

void Game::shoot() {
    auto& currentFloor = floors[player.floor - 1];
    
    int dx = 0, dy = 0;
    std::string dirName;
    char arrowCh = '-';
    
    if (player.facing == DIR_UP) {
        dy = -1; dirName = "up"; arrowCh = '^';
    } else if (player.facing == DIR_DOWN) {
        dy = 1; dirName = "down"; arrowCh = 'v';
    } else if (player.facing == DIR_LEFT) {
        dx = -1; dirName = "left"; arrowCh = '<';
    } else if (player.facing == DIR_RIGHT) {
        dx = 1; dirName = "right"; arrowCh = '>';
    }
    
    int x = player.x + dx;
    int y = player.y + dy;
    int range = 8;
    int dmg = 5;
    
    message = std::string("You shoot ") + dirName + "!";
    messageColor = CYAN;
    render();
    
    for (int i = 0; i < range; i++) {
        if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) break;
        
        if (currentFloor->tiles[y][x].visible) {
            Console console;
            console.print(x, y, arrowCh, YELLOW);
            std::cout.flush();
            Sleep(50);
        }
        
        if (currentFloor->tiles[y][x].type == WALL) {
            message = "Your arrow hits the wall!";
            messageColor = GRAY;
            break;
        }
        
        for (auto& m : currentFloor->monsters) {
            if (m.alive && m.x == x && m.y == y) {
                m.takeDamage(dmg);
                message = std::string("Arrow hits ") + m.name + " for " + std::to_string(dmg) + "!";
                messageColor = GREEN;
                
                if (!m.alive) {
                    message = std::string("Arrow kills the ") + m.name + "! +" + std::to_string(m.expValue) + "xp";
                    messageColor = YELLOW;
                    player.gainExp(m.expValue);
                    currentFloor->tiles[y][x].occupied = false;
                }
                render();
                processMonsters();
                player.starve();
                return;
            }
        }
        
        x += dx;
        y += dy;
    }
    
    render();
    processMonsters();
    player.starve();
}

void Game::processMonsters() {
    auto& currentFloor = floors[player.floor - 1];
    for (auto& m : currentFloor->monsters) {
        if (!m.alive) continue;
        
        int dist = abs(m.x - player.x) + abs(m.y - player.y);
        if (dist > FOV_RADIUS) continue;
        
        int dx = 0, dy = 0;
        if (m.x < player.x) dx = 1;
        else if (m.x > player.x) dx = -1;
        else if (m.y < player.y) dy = 1;
        else if (m.y > player.y) dy = -1;
        
        int newX = m.x + dx;
        int newY = m.y + dy;
        
        // Враги не заходят в магазин
        if (newX >= 0 && newX < MAP_WIDTH && newY >= 0 && newY < MAP_HEIGHT) {
            auto& tile = currentFloor->tiles[newY][newX];
            if (tile.isShop || tile.type == SHOP_FLOOR) continue;
        }
        
        if (abs(player.x - m.x) + abs(player.y - m.y) == 1) {
            player.takeDamage(m.attack);
            message = std::string("The ") + m.name + " hits you for " + std::to_string(m.attack) + " damage!";
            messageColor = RED;
            continue;
        }
        
        if (newX >= 0 && newX < MAP_WIDTH && newY >= 0 && newY < MAP_HEIGHT) {
            auto& tile = currentFloor->tiles[newY][newX];
            if (tile.type == FLOOR && !tile.occupied && !(newX == player.x && newY == player.y) && !tile.isShop) {
                currentFloor->tiles[m.y][m.x].occupied = false;
                m.x = newX; m.y = newY;
                tile.occupied = true;
            }
        }
    }
}

void Game::pickupItem() {
    auto& currentFloor = floors[player.floor - 1];
    bool picked = false;
    
    for (auto it = currentFloor->items.begin(); it != currentFloor->items.end(); ) {
        if (it->x == player.x && it->y == player.y) {
            
            if (it->type == GOLD) {
                player.gold += it->value;
                message = std::string("Picked up ") + std::to_string(it->value) + " gold!";
                messageColor = YELLOW;
                it = currentFloor->items.erase(it);
                picked = true;
                continue;
            }
            
            // Не подбираем товары магазина
            if (it->type == PERMANENT_BOOST) {
                message = "This is shop merchandise. Press B to buy.";
                messageColor = YELLOW;
                ++it;
                continue;
            }
            
            // Оружие и броня дают +5 к характеристикам
            if (it->type == WEAPON) {
                player.attack += 5;
                message = std::string("Equipped ") + it->name + "! Attack +5!";
                messageColor = GREEN;
                it = currentFloor->items.erase(it);
                picked = true;
                continue;
            }
            
            if (it->type == ARMOR) {
                player.defense += 5;
                message = std::string("Equipped ") + it->name + "! Defense +5!";
                messageColor = GREEN;
                it = currentFloor->items.erase(it);
                picked = true;
                continue;
            }
            
            bool stacked = false;
            if (it->type != POTION) {
                for (auto& inv : player.inventory) {
                    if (inv.name == it->name && inv.type == it->type) {
                        inv.quantity += it->quantity;
                        stacked = true;
                        break;
                    }
                }
            }
            
            if (!stacked) {
                player.inventory.push_back(*it);
            }
            
            message = std::string("Picked up ") + it->displayName();
            if (it->quantity > 1) message += " x" + std::to_string(it->quantity);
            messageColor = GREEN;
            it = currentFloor->items.erase(it);
            picked = true;
        } else {
            ++it;
        }
    }
    
    if (!picked) {
        message = "Nothing to pick up here.";
        messageColor = GRAY;
    }
}

void Game::openShop() {
    Console console;
    console.clear();
    console.print(0, 0, "=== MERCHANT ===", YELLOW);
    console.print(0, 1, std::string("Your gold: ") + std::to_string(player.gold), YELLOW);
    console.print(0, 3, "1. Potion of Strength  - 100 gold", BLUE);
    console.print(0, 4, "2. Ration of Food      - 50 gold", DARK_YELLOW);
    console.print(0, 5, "3. Potion of Healing   - 100 gold", RED);
    console.print(0, 7, "Press 1-3 to buy, ESC to leave", GRAY);
    
    std::cout.flush();
    
    char key = 0;
    while (key == 0) {
        if (_kbhit()) {
            key = _getch();
            if (key == 27) return;  // ESC
            
            if (key >= '1' && key <= '3') {
                buyItem(key - '1');
                return;
            }
        }
        Sleep(50);
    }
}
void Game::buyItem(int choice) {
    switch (choice) {
        case 0: // Зелье силы
            if (player.gold >= 100) {
                player.gold -= 100;
                Color strColor = getPotionColor(STRENGTH);
                player.inventory.emplace_back("potion of strength", '!', strColor, POTION, 3);
                player.inventory.back().effect = STRENGTH;
                player.inventory.back().duration = 3;
                player.inventory.back().identified = true;
                message = "Bought Potion of Strength!";
                messageColor = GREEN;
            } else {
                message = "Not enough gold! Need 100.";
                messageColor = RED;
            }
            break;
            
        case 1: // Еда
            if (player.gold >= 50) {
                player.gold -= 50;
                player.inventory.emplace_back("ration of food", '*', DARK_YELLOW, FOOD, 100);
                player.inventory.back().identified = true;
                message = "Bought Ration of Food!";
                messageColor = GREEN;
            } else {
                message = "Not enough gold! Need 50.";
                messageColor = RED;
            }
            break;
            
        case 2: // Зелье лечения
            if (player.gold >= 100) {
                player.gold -= 100;
                Color healColor = getPotionColor(HEAL);
                player.inventory.emplace_back("potion of healing", '!', healColor, POTION, 999);
                player.inventory.back().effect = HEAL;
                player.inventory.back().identified = true;
                message = "Bought Potion of Healing!";
                messageColor = GREEN;
            } else {
                message = "Not enough gold! Need 100.";
                messageColor = RED;
            }
            break;
    }
}

void Game::showInventory() {
    Console console;
    console.clear();
    console.print(0, 0, "=== INVENTORY ===", YELLOW);
    console.print(0, 1, std::string("Gold: ") + std::to_string(player.gold), YELLOW);
    console.print(0, 2, "Press 1-9 to use, ESC to close", GRAY);
    
    if (player.inventory.empty()) {
        console.print(0, 4, "Empty...", GRAY);
    } else {
        for (size_t i = 0; i < player.inventory.size() && i < 9; i++) {
            auto& item = player.inventory[i];
            std::string line = std::to_string(i + 1) + ". " + item.displayName();
            if (item.quantity > 1) line += " x" + std::to_string(item.quantity);
            console.print(0, 4 + i, line, item.color);
        }
    }
    
    console.print(0, 25, "Select item (1-9) or ESC...", DARK_CYAN);
    std::cout.flush();
    
    char key = 0;
    while (key == 0) {
        if (_kbhit()) {
            key = _getch();
            
            if (key == 27) return;
            
            if (key >= '1' && key <= '9') {
                int idx = key - '1';
                if (idx >= 0 && idx < (int)player.inventory.size()) {
                    applyItem(idx);
                    if (player.inventory.empty() || idx >= (int)player.inventory.size()) {
                        return;
                    }
                } else {
                    message = "Invalid selection!";
                    messageColor = RED;
                }
                return;
            }
        }
        Sleep(50);
    }
}

void Game::useItem() {
    if (player.inventory.empty()) {
        message = "Inventory is empty!";
        messageColor = RED;
        return;
    }
    
    std::vector<int> usableIndices;
    for (size_t i = 0; i < player.inventory.size(); i++) {
        if (player.inventory[i].type == POTION || player.inventory[i].type == FOOD) {
            usableIndices.push_back(i);
        }
    }
    
    if (usableIndices.empty()) {
        message = "No usable items!";
        messageColor = RED;
        return;
    }
    
    Console console;
    console.clear();
    console.print(0, 0, "=== USE ITEM ===", YELLOW);
    console.print(0, 1, "Press number (1-9) or ESC to cancel", GRAY);
    
    for (size_t i = 0; i < usableIndices.size() && i < 9; i++) {
        auto& item = player.inventory[usableIndices[i]];
        std::string line = std::to_string(i + 1) + ". " + item.displayName();
        if (item.quantity > 1) line += " x" + std::to_string(item.quantity);
        console.print(0, 3 + i, line, item.color);
    }
    
    console.print(0, 25, "Select item...", DARK_CYAN);
    std::cout.flush();
    
    char key = 0;
    while (key == 0) {
        if (_kbhit()) {
            key = _getch();
            if (key == 27) return;
            
            int idx = key - '1';
            if (idx >= 0 && idx < (int)usableIndices.size()) {
                applyItem(usableIndices[idx]);
                return;
            } else {
                message = "Invalid selection!";
                messageColor = RED;
                return;
            }
        }
        Sleep(50);
    }
}

void Game::applyItem(int index) {
    if (index < 0 || index >= (int)player.inventory.size()) return;
    
    Item& item = player.inventory[index];
    
    switch (item.type) {
        case FOOD:
            player.hunger = 100;
            message = std::string("You eat the ") + item.name + ". Hunger fully restored!";
            messageColor = GREEN;
            item.quantity--;
            break;
            
        case POTION: {
            // Получаем описание цвета
            std::string colorDesc = getPotionDescription(item.color);
            
            // При первом использовании — идентифицируем ВСЕ зелья этого цвета в инвентаре и на карте
            if (!item.identified) {
                item.identified = true;
                
                // Идентифицируем все зелья того же цвета в инвентаре
                for (auto& invItem : player.inventory) {
                    if (invItem.type == POTION && invItem.color == item.color) {
                        invItem.identified = true;
                    }
                }
                
                // Идентифицируем все зелья того же цвета на текущем этаже
                auto& currentFloor = floors[player.floor - 1];
                for (auto& floorItem : currentFloor->items) {
                    if (floorItem.type == POTION && floorItem.color == item.color) {
                        floorItem.identified = true;
                    }
                }
                
                // Сообщение об открытии
                std::string identifyMsg = "You discovered that " + colorDesc + " potions are ";
                
                switch (item.effect) {
                    case HEAL: identifyMsg += "healing potions!"; break;
                    case POISON: identifyMsg += "poison!"; break;
                    case STRENGTH: identifyMsg += "strength potions!"; break;
                    case SPEED: identifyMsg += "speed potions!"; break;
                    default: identifyMsg += "mysterious..."; break;
                }
                
                // Показываем открытие отдельным сообщением перед эффектом
                message = identifyMsg;
                messageColor = CYAN;
                
                // Небольшая задержка чтобы игрок прочитал
                Console console;
                console.print(0, MAP_HEIGHT + 2, message, messageColor);
                std::cout.flush();
                Sleep(800);
            }
            
            // Применяем эффект
            switch (item.effect) {
                case HEAL:
                    player.hp = player.maxHp;
                    message = std::string("You drink the ") + colorDesc + " potion. Fully healed!";
                    messageColor = GREEN;
                    break;
                    
                case POISON:
                    player.poisonTurns = 3;
                    message = std::string("You drink the ") + colorDesc + " potion. You feel sick...";
                    messageColor = RED;
                    break;
                    
                case STRENGTH:
                    player.strengthTurns = 3;
                    player.strengthBonus = 3;
                    message = std::string("You drink the ") + colorDesc + " potion. You feel stronger!";
                    messageColor = YELLOW;
                    break;
                    
                case SPEED:
                    player.speedTurns = 5;
                    message = std::string("You drink the ") + colorDesc + " potion. You feel faster!";
                    messageColor = MAGENTA;
                    break;
                    
                default:
                    player.hp = player.maxHp;
                    message = std::string("You drink the ") + colorDesc + " potion. It heals you!";
                    messageColor = GREEN;
                    break;
            }
            
            item.quantity--;
            break;
        }
            
        case WEAPON:
            message = std::string("You wield the ") + item.name + ".";
            messageColor = YELLOW;
            break;
            
        case ARMOR:
            message = std::string("You wear the ") + item.name + ".";
            messageColor = YELLOW;
            break;
            
        default:
            message = "You don't know how to use this.";
            messageColor = GRAY;
            return;
    }
    
    if (item.quantity <= 0) {
        player.inventory.erase(player.inventory.begin() + index);
    }
}

void Game::showHelp() {
    Console console;
    console.clear();
    console.print(0, 0, "=== ROGUE-LIKE HELP ===", YELLOW);
    
    console.print(0, 2, "MOVEMENT:", CYAN);
    console.print(2, 3, "W / Up Arrow    - Move up", GRAY);
    console.print(2, 4, "S / Down Arrow  - Move down", GRAY);
    console.print(2, 5, "A / Left Arrow  - Move left", GRAY);
    console.print(2, 6, "D / Right Arrow - Move right", GRAY);
    
    console.print(0, 8, "COMBAT:", CYAN);
    console.print(2, 9, "Walk into enemy - Melee attack", GRAY);
    console.print(2, 10, "F - Shoot arrow (5 damage, infinite)", GRAY);
    
    console.print(0, 12, "ITEMS:", CYAN);
    console.print(2, 13, "G - Pickup item", GRAY);
    console.print(2, 14, "U - Use item", GRAY);
    console.print(2, 15, "I - Inventory (press 1-9 to use)", GRAY);
    console.print(2, 16, "B - Buy from merchant (near =)", GRAY);
    
    console.print(0, 18, "POTIONS (by color):", CYAN);
    console.print(2, 19, "RED    = Healing (full HP)", RED);
    console.print(2, 20, "GREEN  = Poison (2 dmg/turn, 3 turns)", GREEN);
    console.print(2, 21, "BLUE   = Strength (+3 atk, 3 turns)", BLUE);
    console.print(2, 22, "VIOLET = Speed (+1 move, 5 turns)", MAGENTA);
    
    console.print(0, 24, "ITEMS:", CYAN);
    console.print(2, 25, ") Sword/Weapon  - +5 Attack when picked up", YELLOW);
    console.print(2, 26, "[ Armor         - +5 Defense when picked up", GREEN);
    console.print(2, 27, "* Food          - Full hunger restore", DARK_YELLOW);
    console.print(2, 28, "$ Gold          - Currency", YELLOW);
    
    console.print(0, 30, "SHOP (floor 2+):", CYAN);
    console.print(2, 31, "Stand near merchant (=) and press B", GRAY);
    console.print(2, 32, "1. Strength Potion - 100g", GRAY);
    console.print(2, 33, "2. Food           - 50g", GRAY);
    console.print(2, 34, "3. Healing Potion - 100g", GRAY);
    console.print(2, 35, "4. Sword +10      - 200g", GRAY);
    console.print(2, 36, "5. Armor +20      - 300g", GRAY);
    
    console.print(0, 38, "SPECIAL:", CYAN);
    console.print(2, 39, "Safe start room - no enemies", GREEN);
    console.print(2, 40, "Shop - enemies cannot enter", GREEN);
    console.print(2, 41, "Speed potion: 3 moves/turn instead of 2", MAGENTA);
    
    console.print(0, 43, "Press any key to return...", DARK_CYAN);
    console.waitKey();
}

void Game::handleMouseClick(int mx, int my) {
    
    
    if (mx < 0 || mx >= MAP_WIDTH || my < 0 || my >= MAP_HEIGHT) {
        int panelX = MAP_WIDTH + 2;
        if (mx >= panelX && my == 22) {
            showHelp();
        }
        return;
    }
    
    int dx = mx - player.x;
    int dy = my - player.y;
    int dist = abs(dx) + abs(dy);
    
    if (dist == 1) {
        if (dx == 1) player.facing = DIR_RIGHT;
        else if (dx == -1) player.facing = DIR_LEFT;
        else if (dy == 1) player.facing = DIR_DOWN;
        else if (dy == -1) player.facing = DIR_UP;
        
        movePlayer(dx, dy);
        player.processEffects();
        
        int movesPerTurn = (player.speedTurns > 0) ? 3 : 2;
        
        if (player.extraMoves > 0) {
            player.extraMoves--;
        } else {
            player.extraMoves = movesPerTurn - 1;
            processMonsters();
            player.starve();
        }
    }
    else if (dist == 0) {
        pickupItem();
    }
}
void Game::populatePotionsForFloor(int floorIdx) {
    auto& currentFloor = floors[floorIdx];
    int numPotions = RandomGen::get().range(2, 4);
    
    for (int i = 0; i < numPotions; i++) {
        auto pos = currentFloor->randomFreeSpot();
        
        int roll = RandomGen::get().range(1, 4);
        PotionEffect effect;
        std::string name;
        int value;
        int duration = 0;
        
        if (roll == 1) {
            effect = HEAL;
            name = "potion of healing";
            value = 999;
        } else if (roll == 2) {
            effect = POISON;
            name = "potion of poison";
            value = 2;
            duration = 3;
        } else if (roll == 3) {
            effect = STRENGTH;
            name = "potion of strength";
            value = 3;
            duration = 3;
        } else {
            effect = SPEED;
            name = "potion of speed";
            value = 1;
            duration = 5;
        }
        
        // ← КЛЮЧЕВОЕ: получаем цвет из глобальной карты
        Color potionColor = getPotionColor(effect);
        
        currentFloor->items.emplace_back(name, '!', potionColor, POTION, value, 1, pos.first, pos.second);
        currentFloor->items.back().effect = effect;
        currentFloor->items.back().duration = duration;
        currentFloor->items.back().identified = true;  // цвет виден, эффект неизвестен до использования
    }
}
void Game::descendStairs() {
    auto& currentFloor = floors[player.floor - 1];
    
    // Проверяем что игрок стоит на лестнице ВНИЗ
    if (player.x == currentFloor->stairsDownX && player.y == currentFloor->stairsDownY) {
        if (player.floor >= MAX_FLOORS) {
            message = "You feel a draft of fresh air... Victory!";
            messageColor = GREEN;
            return;
        }
        
        player.floor++;
        if (player.floor > (int)floors.size()) {
            floors.push_back(std::make_unique<Floor>(player.floor));
            populatePotionsForFloor(player.floor - 1);
        }
        
        auto& newFloor = floors[player.floor - 1];
        auto safePos = newFloor->randomSafeSpot();
        player.x = safePos.first;
        player.y = safePos.second;
        
        player.extraMoves = 1;
        player.poisonTurns = 0;
        player.strengthTurns = 0;
        player.strengthBonus = 0;
        player.speedTurns = 0;
        
        message = std::string("You descend to floor ") + std::to_string(player.floor) + "...";
        messageColor = CYAN;
    } else {
        message = "Stand on stairs (>) and press . or > to descend!";
        messageColor = RED;
    }
}

void Game::deleteSave() {
    std::remove("rogue_save.dat");
}