#include "items.h"

Item::Item(std::string n, char s, Color c, ItemType t, int v, int q, int px, int py)
    : name(std::move(n)), symbol(s), color(c), type(t), value(v), quantity(q), 
      x(px), y(py), identified(false), effect(UNKNOWN), duration(0) {}

std::string Item::displayName() const {
    if (identified) return name;
    
    static const char* scrollNames[] = {
        "crumpled", "dusty", "fragile", "gilded", "heavy",
        "illuminated", "jagged", "knotted", "leathery", "moldy"
    };
    
    if (type == SCROLL) {
        size_t idx = name.empty() ? 0 : (name[0] % 10);
        return std::string("scroll labeled '") + scrollNames[idx] + "'";
    }
    return name;
}