#include <iostream>  
#include "game.h"
#include "console.h"
#include <cstdlib>

int main() {
#ifdef _WIN32
    system("mode con cols=100 lines=30");
#endif

    Console console;
    console.clear();
    console.setColor(YELLOW);
    
    std::cout << R"(
    ============================================
         R O G U E - L I K E
         Console Dungeon Crawler
    ============================================
    
    Inspired by Rogue (1980)
    
    [ Random Generation | Permadeath | Turn-Based ]
    [ Unknown Potions | Resource Management ]
    
    )";
    
    console.setColor(GRAY);
    std::cout << "Press any key to start...";
    console.waitKey();
    
    Game game;
    game.run();
    
    console.clear();
    console.setColor(GRAY);
    std::cout << "\n\nThanks for playing!\n";
    
    return 0;
}