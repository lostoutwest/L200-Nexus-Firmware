#pragma once
#include <Arduino.h>
#include <OneWire.h>

// Three-wire externally powered DS18B20. Conversions run between loop calls.
class CabinProbe {
public:
    void begin(uint8_t pin);
    void update(bool ioAllowed);
    bool valid() const { return good && uint32_t(millis() - lastGood) < 3000; }
    float celsius() const { return temperature; }
private:
    OneWire wire;
    uint8_t address[8] = {};
    bool found = false, converting = false, good = false;
    uint32_t actionAt = 0, lastGood = 0;
    float temperature = 0;
    void lost();
};
extern CabinProbe Cabin;
