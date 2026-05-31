#pragma once
#include <random>
#include <vector>
#include <ctime>

class RandomGen {
    
public:
    std::mt19937 rng;
    static RandomGen& get();
    int range(int min, int max);
    bool chance(int percent);
    template<typename T>
    T& choice(std::vector<T>& vec) {
        return vec[range(0, (int)vec.size() - 1)];
    }
private:
    static RandomGen* instance;
    RandomGen() : rng(static_cast<unsigned>(time(nullptr))) {}
};