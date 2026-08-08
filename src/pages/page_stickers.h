#pragma once
#include <stdint.h>

namespace PageStickers {
    void create();
    void destroy();
    void update();
    void nextSticker();
    bool onGamepad(uint8_t btn);
}
