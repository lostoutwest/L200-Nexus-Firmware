#pragma once
#include <cstdint>
#include <cstring>
struct FakeProbeBus {
    bool present = true, externalPower = true, complete = true, badCrc = false;
    unsigned calls = 0;
    int16_t raw = 376;
    uint8_t command = 0;
};
extern FakeProbeBus probeBus;
class OneWire {
public:
    void begin(uint8_t) {}
    void reset_search() { ++probeBus.calls; }
    bool search(uint8_t* a) {
        ++probeBus.calls;
        if (!probeBus.present) return false;
        const uint8_t rom[8] = {0x28,1,2,3,4,5,6,0};
        memcpy(a,rom,8);a[7]=crc8(a,7);return true;
    }
    uint8_t reset() { ++probeBus.calls;return probeBus.present; }
    void select(const uint8_t*) { ++probeBus.calls; }
    void write(uint8_t v, uint8_t=0) { ++probeBus.calls;probeBus.command=v; }
    uint8_t read_bit() {
        ++probeBus.calls;
        return probeBus.command==0xB4 ? probeBus.externalPower : probeBus.complete;
    }
    void read_bytes(uint8_t* a,uint16_t) {
        ++probeBus.calls;
        const uint8_t scratch[9]={uint8_t(probeBus.raw),uint8_t(uint16_t(probeBus.raw)>>8),75,70,0x7f,0xff,12,16,0};
        memcpy(a,scratch,9);a[8]=crc8(a,8) ^ (probeBus.badCrc ? 1 : 0);
    }
    static uint8_t crc8(const uint8_t* a,uint8_t n) {
        uint8_t c=0;while(n--) {uint8_t v=*a++;for(int i=0;i<8;i++){uint8_t m=(c^v)&1;c>>=1;if(m)c^=0x8c;v>>=1;}}return c;
    }
};
