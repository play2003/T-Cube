#pragma once
#include <stdint.h>

#define NES_INPUT_UP      (1u << 0)
#define NES_INPUT_DOWN    (1u << 1)
#define NES_INPUT_LEFT    (1u << 2)
#define NES_INPUT_RIGHT   (1u << 3)
#define NES_INPUT_SELECT  (1u << 4)
#define NES_INPUT_START   (1u << 5)
#define NES_INPUT_A       (1u << 6)
#define NES_INPUT_B       (1u << 7)

extern volatile uint32_t nesInputState;
extern volatile bool nesActive;
extern volatile bool nesQuitRequested;
extern volatile bool nesRunning;

void nesInputWrite(uint32_t mask);
uint32_t nesInputRead();

void nesStart(const char *romPath);
void nesStop();
