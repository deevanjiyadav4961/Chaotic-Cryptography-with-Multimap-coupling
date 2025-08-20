#ifndef CHAOS_H
#define CHAOS_H

#include <stdint.h>
#include <stddef.h>
#include "Keys.h"

// Define bit array size
#define BIT_SIZE 256


void generateChaoticBitstream();
uint8_t getByte(int pos);
#endif