#ifndef KEYS_H
#define KEYS_H

#include <Arduino.h>

// Structure to hold initial conditions for chaotic systems
typedef struct {
    uint32_t x;   // Logistic map
    uint32_t y;   // Tent map
    uint32_t hx;  // Henon map x
    uint32_t hy;  // Henon map y
    uint32_t lx;  // Lorenz system x
    uint32_t ly;  // Lorenz system y
    uint32_t lz;  // Lorenz system z
} initial_condition;

// Function prototypes
void serializeInitialCondition(uint8_t* output);
bool deserializeInitialCondition(const uint8_t* input);
void updateKeys();
void generateKeys();

#endif