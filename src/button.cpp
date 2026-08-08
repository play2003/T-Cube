#include "button.h"

Button button;

void Button::init() {
    pinMode(PIN_BUTTON_1, INPUT_PULLUP);
    pinMode(PIN_BUTTON_2, INPUT_PULLUP);
    _resetState(_btn1, PIN_BUTTON_1);
    _resetState(_btn2, PIN_BUTTON_2);
}

void Button::_resetState(ButtonState &btn, int pin) {
    btn.pin = pin;
    btn.rawState = digitalRead(pin);
    btn.stableState = btn.rawState;
    btn.lastStable = btn.rawState;
    btn.lastChange = 0;
    btn.pressStart = 0;
    btn.lastClick = 0;
    btn.clickCount = 0;
    btn.longPressed = false;
    btn.longPressedReported = false;
    btn.clicked = false;
    btn.doubleClicked = false;
    btn.released = false;
    btn.held = false;
}

void Button::reset() {
    _resetState(_btn1, PIN_BUTTON_1);
    _resetState(_btn2, PIN_BUTTON_2);
}

void Button::_updateButton(ButtonState &btn) {
    btn.rawState = digitalRead(btn.pin);
    btn.clicked = false;
    btn.doubleClicked = false;
    btn.released = false;

    // Debounce
    if (btn.rawState != btn.stableState) {
        if (btn.lastChange == 0) {
            btn.lastChange = millis();
        } else if (millis() - btn.lastChange >= DEBOUNCE_MS) {
            btn.stableState = btn.rawState;
            btn.lastChange = 0;
        }
    } else {
        btn.lastChange = 0;
    }

    // Edge detection
    bool pressed = (btn.stableState == LOW && btn.lastStable == HIGH);
    bool released = (btn.stableState == HIGH && btn.lastStable == LOW);

    if (pressed) {
        btn.pressStart = millis();
        btn.longPressed = false;
    }

    btn.held = (btn.stableState == LOW && btn.pressStart > 0);

    if (released) {
        btn.released = true;
        btn.longPressed = false;
        unsigned long dur = millis() - btn.pressStart;
        if (dur < LONG_PRESS_MS) {
            btn.clickCount++;
            btn.lastClick = millis();
            btn.clicked = true;
        }
    }

    // Long press detection
    if (btn.stableState == LOW && !btn.longPressed && btn.pressStart > 0 &&
        millis() - btn.pressStart >= LONG_PRESS_MS) {
        btn.longPressed = true;
        btn.longPressedReported = false;
    }

    // Double-click detection
    if (btn.clickCount >= 2 && millis() - btn.lastClick <= DOUBLE_CLICK_MS) {
        btn.doubleClicked = true;
        btn.clickCount = 0;
    }

    // Timeout click count
    if (btn.clickCount > 0 && millis() - btn.lastClick > DOUBLE_CLICK_MS) {
        btn.clickCount = 0;
    }

    btn.lastStable = btn.stableState;
}

void Button::update() {
    _updateButton(_btn1);
    _updateButton(_btn2);
}

bool Button::clicked(int pin) {
    if (pin == PIN_BUTTON_1) return _btn1.clicked;
    if (pin == PIN_BUTTON_2) return _btn2.clicked;
    return false;
}

bool Button::doubleClicked(int pin) {
    if (pin == PIN_BUTTON_1) return _btn1.doubleClicked;
    if (pin == PIN_BUTTON_2) return _btn2.doubleClicked;
    return false;
}

bool Button::longPressed(int pin) {
    ButtonState *b = nullptr;
    if (pin == PIN_BUTTON_1) b = &_btn1;
    else if (pin == PIN_BUTTON_2) b = &_btn2;
    if (!b) return false;
    if (b->longPressed && !b->longPressedReported) {
        b->longPressedReported = true;
        return true;
    }
    return false;
}

bool Button::isHeld(int pin) {
    if (pin == PIN_BUTTON_1) return _btn1.held;
    if (pin == PIN_BUTTON_2) return _btn2.held;
    return false;
}

bool Button::justReleased(int pin) {
    if (pin == PIN_BUTTON_1) return _btn1.released;
    if (pin == PIN_BUTTON_2) return _btn2.released;
    return false;
}

unsigned long Button::pressDuration(int pin) {
    if (isHeld(pin)) {
        if (pin == PIN_BUTTON_1) return millis() - _btn1.pressStart;
        if (pin == PIN_BUTTON_2) return millis() - _btn2.pressStart;
    }
    return 0;
}

bool Button::bothHeld() {
    return _btn1.held && _btn2.held;
}