#pragma once
#include <Arduino.h>
#include <WebServer.h>

#define GP_QUEUE_SIZE 32

// ============================================================
// T-Cube Gamepad Button Behavior Specification
// ============================================================
//
// Design principle: Nintendo-style (A=confirm, B=back)
//
// Layer 1: Global defaults (apply to all pages)
// ─────────────────────────────────────────────
//   A      → Confirm / Next page
//   B      → Back / Scroll down (or → Clock if no scroll)
//   X      → System: cycle brightness
//   Y      → System: toggle auto-rotate (reserved)
//   UP     → Scroll up
//   DOWN   → Scroll down
//   LEFT   → Previous page
//   RIGHT  → Next page
//   START  → Enter/exit config portal (system, never overridden)
//   SELECT → (reserved for future system use)
//
// Layer 2: Page overrides (pages may override A/B/X/Y only)
// ─────────────────────────────────────────────
//   Pages CANNOT override: UP, DOWN, LEFT, RIGHT, START, SELECT
//   Pages CAN override:    A, B, X, Y
//
//   If page returns true  → page handled it, global default skipped
//   If page returns false → global default applies
//
// Page-specific behavior:
// ─────────────────────────────────────────────
//   Clock     : (no override, all global defaults)
//   Schedule  : (no override)
//   Pet       : A=feed  B=stroke  X=play  (Y=reserved)
//   Stickers  : A=next sticker  (B/X/Y: global default)
//   Message   : (no override)
//   Recipe    : (no override)
//   Weather   : (no override)
//
// Physical button mapping (fixed, never changes):
// ─────────────────────────────────────────────
//   BOOT  click      → A
//   BTN2  click      → B
//   BOOT  long-press → START
//
// ============================================================

enum GpButton : uint8_t {
    GP_NONE   = 0,
    GP_UP     = 1,
    GP_DOWN   = 2,
    GP_LEFT   = 3,
    GP_RIGHT  = 4,
    GP_A      = 5,
    GP_B      = 6,
    GP_X      = 7,
    GP_Y      = 8,
    GP_START  = 9,
    GP_SELECT = 10,
    GP_COUNT  = 11
};

const char* gpButtonName(uint8_t btn);
uint8_t gpButtonFromName(const char *name);

class Gamepad {
public:
    void press(uint8_t btn);
    void release(uint8_t btn);
    bool held(uint8_t btn) const;
    uint8_t consume();
    void clear();

    void registerRoutes(WebServer &server);

private:
    uint32_t _heldMask = 0;
    uint8_t _queue[GP_QUEUE_SIZE];
    uint8_t _qHead = 0, _qTail = 0, _qCount = 0;
};

extern Gamepad gamepad;
