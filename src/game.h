#pragma once
#include <vector>
#include <memory>
#include <string>
#include <map>
#include "console.h"
#include "items.h" 
#include "player.h"
#include "dungeon.h"

class Game {
    Player player;
    std::vector<std::unique_ptr<Floor>> floors;
    bool running;
    bool gameOver;
    std::string message;
    Color messageColor;
    std::vector<std::string> identifiedItems;
    int lastMouseX, lastMouseY;
    bool inShop;
    
    // ← НОВОЕ: глобальная карта цветов зелий для всего забега
    std::map<Color, PotionEffect> potionColorMap;
    std::vector<Color> availablePotionColors;
    bool potionColorsInitialized;
    
public:
    Game();
    void run();
    
private:
    void updateFOV();
    void render();
    void renderHUD();
    void processInput();
    void movePlayer(int dx, int dy);
    void processMonsters();
    void pickupItem();
    void showInventory();
    void useItem();
    void applyItem(int index);
    void showHelp();
    void descendStairs();
    void deleteSave();
    void shoot();
    void handleMouseClick(int mx, int my);
    void openShop();
    void buyItem(int choice);
    
    void populatePotionsForFloor(int floorIdx);
    
    // ← НОВОЕ: инициализация цветов зелий
    void initializePotionColors();
    Color getPotionColor(PotionEffect effect);
    std::string getPotionDescription(Color color);
    
    Item* findWeapon();
    Item* findArmor();
};