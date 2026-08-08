#include "pet_stats.h"
#include "config.h"
#include "logger.h"
#include <Preferences.h>

static const char *TAG = "PetStats";

PetStatsManager petStats;

static uint8_t clamp(uint8_t v, uint8_t max) {
    return v > max ? max : v;
}

void PetStatsManager::init() {
    _load();
    LOGI(TAG, "loaded: hunger=%d happy=%d iq=%d health=%d",
         _stats.hunger, _stats.happy, _stats.iq, _stats.health);
}

void PetStatsManager::_load() {
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE_INFO, true);
    _stats.hunger = prefs.getUChar("pet_hunger", 80);
    _stats.happy  = prefs.getUChar("pet_happy", 70);
    _stats.iq     = prefs.getUChar("pet_iq", 10);
    _stats.health = prefs.getUChar("pet_health", 90);
    prefs.end();
}

void PetStatsManager::save() {
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE_INFO, false);
    prefs.putUChar("pet_hunger", _stats.hunger);
    prefs.putUChar("pet_happy", _stats.happy);
    prefs.putUChar("pet_iq", _stats.iq);
    prefs.putUChar("pet_health", _stats.health);
    prefs.end();
}

void PetStatsManager::feed(uint8_t amount) {
    _stats.hunger = clamp(_stats.hunger + amount, 100);
    save();
    LOGI(TAG, "feed +%d -> hunger=%d", amount, _stats.hunger);
}

void PetStatsManager::play(uint8_t amount) {
    _stats.happy = clamp(_stats.happy + amount, 100);
    save();
    LOGI(TAG, "play +%d -> happy=%d", amount, _stats.happy);
}

void PetStatsManager::learn(uint8_t amount) {
    _stats.iq = clamp(_stats.iq + amount, 100);
    save();
    LOGI(TAG, "learn +%d -> iq=%d", amount, _stats.iq);
}

void PetStatsManager::rest(uint8_t amount) {
    _stats.health = clamp(_stats.health + amount, 100);
    save();
    LOGI(TAG, "rest +%d -> health=%d", amount, _stats.health);
}

void PetStatsManager::decay() {
    _stats.hunger = (_stats.hunger > 1) ? _stats.hunger - 1 : 0;
    _stats.happy  = (_stats.happy > 1) ? _stats.happy - 1 : 0;
    if (_stats.hunger < 20 || _stats.happy < 20) {
        _stats.health = (_stats.health > 2) ? _stats.health - 2 : 0;
    }
    save();
    LOGI(TAG, "decay: hunger=%d happy=%d health=%d", _stats.hunger, _stats.happy, _stats.health);
}
