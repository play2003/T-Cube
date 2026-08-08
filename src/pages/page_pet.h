#pragma once
#include <stdint.h>

namespace PagePet {
    void create();
    void destroy();
    void update();
    bool onGamepad(uint8_t btn);
}