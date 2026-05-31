#include "dungeon.h"
#include <algorithm>

Floor::Floor(int num) : stairsDownX(0), stairsDownY(0), stairsUpX(0), stairsUpY(0), 
                        floorNumber(num), hasShop(false), shopX(0), shopY(0) {
    tiles.resize(MAP_HEIGHT, std::vector<Tile>(MAP_WIDTH));
    generate();
}

void Floor::generate() {
    for (auto& row : tiles)
        for (auto& t : row)
            t = Tile();
    
    // 1. Стартовая комната (безопасная)
    Room startRoom(2, 2, 8, 6, false, 0);
    createRoom(startRoom, 0);
    rooms.push_back(startRoom);
    
    stairsUpX = startRoom.cx();
    stairsUpY = startRoom.cy();
    tiles[stairsUpY][stairsUpX].type = STAIRS_UP;
    
    // 2. Основные комнаты (3-5 штук)
    int numRooms = RandomGen::get().range(3, 5);
    for (int i = 1; i <= numRooms; i++) {
        int w = RandomGen::get().range(6, 12);
        int h = RandomGen::get().range(4, 8);
        int x = RandomGen::get().range(10, MAP_WIDTH - w - 1);
        int y = RandomGen::get().range(1, MAP_HEIGHT - h - 1);
        
        Room newRoom(x, y, w, h, false, i);
        bool overlaps = false;
        for (const auto& r : rooms) {
            if (x <= r.x + r.w && x + w >= r.x && y <= r.y + r.h && y + h >= r.y) {
                overlaps = true;
                break;
            }
        }
        
        if (!overlaps) {
            createRoom(newRoom, i);
            connectRooms(rooms.back(), newRoom);  // ← СОЕДИНЯЕМ КОРИДОРОМ
            rooms.push_back(newRoom);
        }
    }
    
    // 3. Магазин ТОЛЬКО на 3 этаже (соединён с последней комнатой)
    if (floorNumber == 3) {
        createShop();
    }
    
    // 4. ГАРАНТИРОВАННАЯ комната со спуском (последняя, после магазина)
    createStairsRoom();
    
    populateMonsters();
    populateItems();
    populateFood();
}

void Floor::createRoom(const Room& r, int id) {
    for (int y = r.y; y < r.y + r.h; y++) {
        for (int x = r.x; x < r.x + r.w; x++) {
            tiles[y][x].type = r.isShop ? SHOP_FLOOR : FLOOR;
            tiles[y][x].roomId = id;
            tiles[y][x].isShop = r.isShop;
        }
    }
}

void Floor::connectRooms(const Room& a, const Room& b) {
    int x1 = a.cx(), y1 = a.cy();
    int x2 = b.cx(), y2 = b.cy();
    
    if (RandomGen::get().chance(50)) {
        for (int x = std::min(x1, x2); x <= std::max(x1, x2); x++)
            if (tiles[y1][x].type == WALL) tiles[y1][x].type = FLOOR;
        for (int y = std::min(y1, y2); y <= std::max(y1, y2); y++)
            if (tiles[y][x2].type == WALL) tiles[y][x2].type = FLOOR;
    } else {
        for (int y = std::min(y1, y2); y <= std::max(y1, y2); y++)
            if (tiles[y][x1].type == WALL) tiles[y][x1].type = FLOOR;
        for (int x = std::min(x1, x2); x <= std::max(x1, x2); x++)
            if (tiles[y2][x].type == WALL) tiles[y2][x].type = FLOOR;
    }
}

void Floor::createShop() {
    int attempts = 0;
    while (attempts < 50) {
        // Магазин рядом с последней основной комнатой
        auto& lastRoom = rooms.back();
        int x = lastRoom.x + lastRoom.w + RandomGen::get().range(3, 8);
        int y = lastRoom.y + RandomGen::get().range(-2, 2);
        
        // Проверка границ
        if (x + 6 >= MAP_WIDTH - 1) { attempts++; continue; }
        if (y < 1 || y + 4 >= MAP_HEIGHT - 1) { attempts++; continue; }
        
        bool overlaps = false;
        for (const auto& r : rooms) {
            if (x <= r.x + r.w + 1 && x + 6 >= r.x - 1 && 
                y <= r.y + r.h + 1 && y + 4 >= r.y - 1) {
                overlaps = true;
                break;
            }
        }
        
        if (!overlaps) {
            Room shop(x, y, 6, 4, true, 999);
            createRoom(shop, 999);
            connectRooms(lastRoom, shop);  // ← СОЕДИНЯЕМ С ПОСЛЕДНЕЙ КОМНАТОЙ
            rooms.push_back(shop);
            
            shopX = shop.cx();
            shopY = shop.cy();
            hasShop = true;
            
            // Торговец в центре магазина
            items.emplace_back("Merchant", '&', YELLOW, GOLD, 0, 1, shopX, shopY);
            
            // Товары рядом с торговцем (визуально)
            items.emplace_back("Sword +10", ')', YELLOW, PERMANENT_BOOST, 10, 1, shopX - 1, shopY);
            items.back().identified = true;
            
            items.emplace_back("Armor +20", '[', GREEN, PERMANENT_BOOST, 20, 1, shopX + 1, shopY);
            items.back().identified = true;
            
            return;
        }
        attempts++;
    }
}
void Floor::createStairsRoom() {
    int attempts = 0;
    while (attempts < 50) {
        // Комната со спуском далеко от всего
        int w = RandomGen::get().range(4, 6);
        int h = RandomGen::get().range(3, 5);
        int x = RandomGen::get().range(MAP_WIDTH / 2, MAP_WIDTH - w - 2);
        int y = RandomGen::get().range(2, MAP_HEIGHT - h - 2);
        
        bool overlaps = false;
        for (const auto& r : rooms) {
            if (x <= r.x + r.w + 2 && x + w >= r.x - 2 && 
                y <= r.y + r.h + 2 && y + h >= r.y - 2) {
                overlaps = true;
                break;
            }
        }
        
        if (!overlaps) {
            Room stairsRoom(x, y, w, h, false, 1000);
            createRoom(stairsRoom, 1000);
            
            // Соединяем с ближайшей комнатой
            if (!rooms.empty()) {
                connectRooms(rooms.back(), stairsRoom);
            }
            rooms.push_back(stairsRoom);
            
            stairsDownX = stairsRoom.cx();
            stairsDownY = stairsRoom.cy();
            tiles[stairsDownY][stairsDownX].type = STAIRS_DOWN;
            return;
        }
        attempts++;
    }
    
    // Fallback: спуск в последней комнате
    if (!rooms.empty()) {
        auto& lastRoom = rooms.back();
        stairsDownX = lastRoom.cx();
        stairsDownY = lastRoom.cy();
        tiles[stairsDownY][stairsDownX].type = STAIRS_DOWN;
    }
}
void Floor::populateMonsters() {
    std::vector<std::pair<std::string, char>> monsterTypes = {
        {"kobold", 'k'}, {"goblin", 'g'}, {"orc", 'o'},
        {"troll", 'T'}, {"skeleton", 's'}, {"rat", 'r'}
    };
    
    int count = RandomGen::get().range(3, 5) + floorNumber;
    
    for (int i = 0; i < count; i++) {
        int attempts = 0;
        bool placed = false;
        
        while (attempts < 100 && !placed) {
            // Не спавним в стартовой комнате (room 0) и магазине
            if (rooms.size() <= 1) break;
            
            int roomIdx = RandomGen::get().range(1, (int)rooms.size() - 1);
            auto& room = rooms[roomIdx];
            
            // Пропускаем магазин
            if (room.isShop) {
                attempts++;
                continue;
            }
            
            int x = RandomGen::get().range(room.x + 1, room.x + room.w - 2);
            int y = RandomGen::get().range(room.y + 1, room.y + room.h - 2);
            
            int dist = abs(x - stairsUpX) + abs(y - stairsUpY);
            
            if (dist >= 7 && 
                x > 0 && x < MAP_WIDTH-1 && y > 0 && y < MAP_HEIGHT-1 &&
                tiles[y][x].type == FLOOR && !tiles[y][x].occupied && !tiles[y][x].isShop) {
                
                auto& type = RandomGen::get().choice(monsterTypes);
                int tier = floorNumber;
                Monster m(type.first, type.second, RED, 10 + tier * 5, 3 + tier * 2, tier, 5 + tier * 3);
                m.x = x; m.y = y;
                monsters.push_back(m);
                tiles[y][x].occupied = true;
                placed = true;
            }
            attempts++;
        }
    }
}


void Floor::populateItems() {
    // Оружие и броня с +5 к характеристикам
    if (RandomGen::get().chance(40)) {
        auto pos = randomFreeSpot();
        items.emplace_back("sword", ')', YELLOW, WEAPON, 5, 1, pos.first, pos.second);
        items.back().identified = true;
    }
    if (RandomGen::get().chance(40)) {
        auto pos = randomFreeSpot();
        items.emplace_back("armor", '[', GREEN, ARMOR, 5, 1, pos.first, pos.second);
        items.back().identified = true;
    }
    
    // Зелья теперь генерирует Game, но оставим место
    
    int numGold = RandomGen::get().range(2, 4);
    for (int i = 0; i < numGold; i++) {
        auto pos = randomFreeSpot();
        int amount = RandomGen::get().range(10, 50) * floorNumber;
        items.emplace_back("gold", '$', YELLOW, GOLD, amount, 1, pos.first, pos.second);
        items.back().identified = true;
    }
}
void Floor::populateFood() {
    // Еда на каждом 20x20
    for (int gridY = 0; gridY < MAP_HEIGHT; gridY += 20) {
        for (int gridX = 0; gridX < MAP_WIDTH; gridX += 20) {
            for (int attempt = 0; attempt < 100; attempt++) {
                int x = gridX + RandomGen::get().range(0, 19);
                int y = gridY + RandomGen::get().range(0, 19);
                
                if (x > 0 && x < MAP_WIDTH - 1 && y > 0 && y < MAP_HEIGHT - 1) {
                    if (tiles[y][x].type == FLOOR && !tiles[y][x].occupied && !tiles[y][x].isShop) {
                        items.emplace_back("ration of food", '*', DARK_YELLOW, FOOD, 100, 1, x, y);
                        items.back().identified = true;
                        break;
                    }
                }
            }
        }
    }
}

std::pair<int, int> Floor::randomFreeSpot() {
    int attempts = 0;
    while (attempts < 1000) {
        if (rooms.empty()) return std::make_pair(MAP_WIDTH/2, MAP_HEIGHT/2);
        
        // Пропускаем стартовую комнату и магазин
        int roomIdx = RandomGen::get().range(1, (int)rooms.size() - 1);
        if (roomIdx >= (int)rooms.size()) roomIdx = 0;
        
        auto& room = rooms[roomIdx];
        if (room.isShop || (room.x == 2 && room.y == 2)) {
            attempts++;
            continue;
        }
        
        int x = RandomGen::get().range(room.x + 1, room.x + room.w - 2);
        int y = RandomGen::get().range(room.y + 1, room.y + room.h - 2);
        
        if (x > 0 && x < MAP_WIDTH-1 && y > 0 && y < MAP_HEIGHT-1) {
            if (tiles[y][x].type == FLOOR && !tiles[y][x].occupied && !tiles[y][x].isShop) {
                return std::make_pair(x, y);
            }
        }
        attempts++;
    }
    if (!rooms.empty()) return std::make_pair(rooms[0].cx(), rooms[0].cy());
    return std::make_pair(MAP_WIDTH/2, MAP_HEIGHT/2);
}

std::pair<int, int> Floor::randomSafeSpot() {
    // Точка в стартовой комнате (room 0)
    if (!rooms.empty()) {
        auto& room = rooms[0];
        return std::make_pair(room.cx(), room.cy());
    }
    return std::make_pair(MAP_WIDTH/2, MAP_HEIGHT/2);
}