#pragma once
#include <Arduino.h>

// ADS1115 at 0x48 on the existing tilt I2C bus. A2, 0.6x input divider.
// Read-only telemetry; never controls ignition, alarm or starter.
class OilPressureSensor {
public:
    void begin();
    void update(bool ioAllowed);
    bool valid() const { return good && uint32_t(millis() - lastGood) < 1500; }
    float psi() const { return pressure; }
    static bool decode(int16_t raw, float& psi);
private:
    bool converting = false, good = false;
    uint32_t actionAt = 0, lastGood = 0;
    float pressure = 0;
    bool writeConfig();
    bool readRegister(uint8_t reg, uint16_t& value);
};
extern OilPressureSensor OilPressure;
