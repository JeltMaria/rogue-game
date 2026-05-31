#include "utils.h"

RandomGen* RandomGen::instance = nullptr;

RandomGen& RandomGen::get() {
    if (!instance) instance = new RandomGen();
    return *instance;
}

int RandomGen::range(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(rng);
}

bool RandomGen::chance(int percent) {
    return range(1, 100) <= percent;
}