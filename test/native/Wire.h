#pragma once
#include <cstdint>
#include <cassert>
#include <vector>
struct FakeWire {
    bool present = true, ready = true, shortRead = false, wrongConfig = false;
    uint16_t raw = 2400, config = 0;
    uint8_t pointer = 0, index = 0;
    unsigned calls = 0;
    std::vector<uint8_t> tx;
    void beginTransmission(uint8_t addr) { ++calls; assert(addr == 0x48); tx.clear(); }
    void write(uint8_t b) { tx.push_back(b); }
    uint8_t endTransmission(bool = true) {
        if (!present) return 2;
        assert(tx.size() == 1 || tx.size() == 3);
        pointer = tx[0];
        if (tx.size() == 3) { assert(pointer == 1); config = uint16_t(tx[1]) << 8 | tx[2]; }
        return 0;
    }
    uint8_t requestFrom(uint8_t addr, uint8_t n) { ++calls; assert(addr == 0x48 && n == 2); index=0; return shortRead ? 1 : n; }
    int read() {
        uint16_t value = pointer == 0 ? raw : ((config & 0x7FFF) | (ready ? 0x8000 : 0));
        if (pointer == 1 && wrongConfig) value ^= 0x1000;
        return index++ == 0 ? value >> 8 : value & 255;
    }
};
extern FakeWire Wire;
