#pragma once
#include <Arduino.h>
#include <stdint.h>

struct PetStats {
    uint8_t hunger;
    uint8_t happy;
    uint8_t iq;
    uint8_t health;
};

class PetStatsManager {
public:
    void init();
    PetStats get() const { return _stats; }
    void feed(uint8_t amount);
    void play(uint8_t amount);
    void learn(uint8_t amount);
    void rest(uint8_t amount);
    void decay();
    void save();

private:
    PetStats _stats = {80, 70, 10, 90};
    void _load();
};

extern PetStatsManager petStats;
