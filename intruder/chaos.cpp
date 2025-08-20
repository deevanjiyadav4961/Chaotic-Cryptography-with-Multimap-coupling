#include "Chaos.h"
#include "Keys.h"
#include <Arduino.h>

extern initial_condition ic;

// Define the bitArray (this is the actual definition)
uint8_t bitArray[(BIT_SIZE + 7) / 8] = {0};

// Bit extraction with improved mixing
static inline uint8_t generate_bit(uint32_t x, uint32_t y, uint32_t hx, uint32_t hy,
                                   uint32_t lx, uint32_t ly, uint32_t lz) {
    uint32_t mixed = (x ^ (y << 3)) + (hx ^ (hy >> 2)) * ((lx & 0xFF) ^ (ly & 0xFF)) + lz;


    //Wrong Mixing Parameters
    mixed ^= mixed >> 10; //13 -> 10
    mixed *= 0x85ebca6b;
    mixed ^= mixed >> 13;
    mixed *= 0xc2b2ae35;
    mixed ^= mixed >> 16;

    uint8_t b1 = (mixed >> 5) & 1; //7 -> 5
    uint8_t b2 = (mixed >> 16) & 1;
    uint8_t b3 = (mixed >> 20) & 1; //24 -> 20

    return b1 ^ b2 ^ b3;
}

void generateChaoticBitstream() {
    for (size_t i = 0; i < (BIT_SIZE + 7) / 8; i++) {
        bitArray[i] = 0;
    }

    enum {
        R1 = 1000,    // 3.90625 * 256 (Logistic map)
        R2 = 500,     // 1.953125 * 256 (Tent map)
        A = 358,      // 1.4 * 256 (Henon)
        B = 77,       // 0.3 * 256
        Sigma = 2560, // 10 * 256 (Lorenz)
        Rho = 7168,   // 28 * 256
        Beta = 683    // 2.667 * 256
    };

    uint32_t x = ic.x % 65536;
    uint32_t y = ic.y % 65536;
    uint32_t hx = ic.hx % 65536;
    uint32_t hy = ic.hy % 65536;
    uint32_t lx = ic.lx % 655360;
    uint32_t ly = ic.ly % 655360;
    uint32_t lz = ic.lz % 655360;

    for (int i = 0; i < 100; i++) {
        uint32_t x_new = (R1 * x * (65536 - x)) >> 16;

        uint32_t y_temp = (y < 32768) ? y : 65536 - y;
        uint32_t y_new = (R2 * y_temp) >> 8;

        uint32_t hx_sq = ((hx * hx) >> 16) & 0xFFFFFF;
        uint32_t hx_new = 65536 - ((A * hx_sq) >> 8) + hy;
        uint32_t hy_new = (B * hx) >> 8;

        uint32_t dx = ((Sigma * (ly - lx)) >> 8);
        uint32_t dy = (((lx * (Rho - (lz >> 8))) >> 8) - ly);
        uint32_t dz = (((lx * ly) >> 16) - ((Beta * lz) >> 8));

        lx = (lx + (dx >> 6)) % 655360;
        ly = (ly + (dy >> 6)) % 655360;
        lz = (lz + (dz >> 6)) % 655360;

        x = x_new & 0xFFFF;
        y = y_new & 0xFFFF;
        hx = hx_new & 0xFFFF;
        hy = hy_new & 0xFFFF;
    }

    for (size_t i = 0; i < BIT_SIZE; i++) {
        uint32_t x_new = (R1 * x * (65536 - x)) >> 16;

        uint32_t y_temp = (y < 32768) ? y : 65536 - y;
        uint32_t y_new = (R2 * y_temp) >> 8;

        uint32_t hx_sq = ((hx * hx) >> 16) & 0xFFFF;
        uint32_t hx_new = 65536 - ((A * hx_sq) >> 8) + hy;
        uint32_t hy_new = (B * hx) >> 8;

        uint32_t dx = ((Sigma * (ly - lx)) >> 8);
        uint32_t dy = (((lx * (Rho - (lz >> 8))) >> 8) - ly);
        uint32_t dz = (((lx * ly) >> 16) - ((Beta * lz) >> 8));

        lx = (lx + (dx >> 6)) % 655360;
        ly = (ly + (dy >> 6)) % 655360;
        lz = (lz + (dz >> 6)) % 655360;

        x = x_new & 0xFFFF;
        y = y_new & 0xFFFF;
        hx = hx_new & 0xFFFF;
        hy = hy_new & 0xFFFF;

        if (generate_bit(x, y, hx, hy, lx, ly, lz)) {
            bitArray[i / 8] |= (1 << (i % 8));
        }

        if ((i & 0x3F) == 0x3F) {
            x ^= (lz & 0xFF);
            y ^= (lx & 0xFF);
            hx ^= (ly & 0xFF);
        }
    }
}

uint8_t getByte(int pos) {
  return bitArray[pos % (BIT_SIZE/8)];
}
