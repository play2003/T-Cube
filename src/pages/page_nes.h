#pragma once
#include <stdint.h>

namespace PageNes {
    void create();
    void destroy();
    void update();
    bool onGamepad(uint8_t btn);
    void updateInput();
}
