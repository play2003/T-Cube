#pragma once

#include <Arduino.h>
#include "config.h"

#define DEBOUNCE_MS       30
#define DOUBLE_CLICK_MS   400
#define LONG_PRESS_MS     1000
#define COMBO_MS          300

class Button {
public:
    void init();
    void update();

    void reset();
    bool clicked(int pin);
    bool doubleClicked(int pin);
    bool longPressed(int pin);
    bool isHeld(int pin);
    bool justReleased(int pin);
    unsigned long pressDuration(int pin);
    bool bothHeld();

private:
    struct ButtonState {
        int pin;
        bool rawState;
        bool stableState;
        bool lastStable;
        unsigned long lastChange;
        unsigned long pressStart;
        unsigned long lastClick;
        int clickCount;
        bool longPressed;
        bool longPressedReported;
        bool clicked;
        bool doubleClicked;
        bool released;
        bool held;
    };

    ButtonState _btn1 = {PIN_BUTTON_1, HIGH, HIGH, HIGH, 0, 0, 0, 0, false, false, false, false, false};
    ButtonState _btn2 = {PIN_BUTTON_2, HIGH, HIGH, HIGH, 0, 0, 0, 0, false, false, false, false, false};

    void _updateButton(ButtonState &btn);
    void _resetState(ButtonState &btn, int pin);
};

extern Button button;