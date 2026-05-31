#pragma once
#include <vector>
#include <utility>
#include "console.h"
#include "items.h"
#include "monsters.h"
#include "utils.h"

const int MAP_WIDTH = 60;
const int MAP_HEIGHT = 20;
const int MAX_FLOORS = 5;
const int FOV_RADIUS = 5;

enum TileType { WALL = '#', FLOOR = '.', DOOR = '+', 
                STAIRS_DOWN = '>', STAIRS_UP = '<', EMPTY = ' ', SHOP_FLOOR = '=' };

struct Tile {
    TileType type;
    bool explored;
    bool visible;
    bool occupied;
    int roomId;
    bool isShop;        // ← НОВОЕ: тайл магазина
    Tile() : type(WALL), explored(false), visible(false), occupied(false), roomId(-1), isShop(false) {}
};

struct Room {
    int x, y, w, h;
    bool isShop;  
    int roomId;       // ← НОВОЕ: комната магазина
    Room(int x_, int y_, int w_, int h_, bool shop = false, int id = -1) 
        : x(x_), y(y_), w(w_), h(h_), isShop(shop), roomId(id) {}
    int cx() const { return x + w/2; }
    int cy() const { return y + h/2; }
};

class Floor {
public:
    std::vector<std::vector<Tile>> tiles;
    std::vector<Room> rooms;
    std::vector<Monster> monsters;
    std::vector<Item> items;
    int stairsDownX, stairsDownY, stairsUpX, stairsUpY;
    int floorNumber;
    bool hasShop;       // ← НОВОЕ: есть ли магазин
    int shopX, shopY;   // ← НОВОЕ: координаты магазина
    
    Floor(int num);
    void generate();
    std::pair<int, int> randomFreeSpot();
    std::pair<int, int> randomSafeSpot();  // ← НОВОЕ: точка без врагов
    
private:
    void createRoom(const Room& r, int id);
    void connectRooms(const Room& a, const Room& b);
    void populateMonsters();
    void populateItems();
    void populateFood();
    void createShop(); 
    void createStairsRoom();  // ← НОВОЕ: создание магазина
};