#include "../include/OilPressure.h"
#include <Wire.h>

namespace {
constexpr uint8_t ADDRESS = 0x48;
// OS=start, MUX=AIN2/GND, PGA=±4.096 V, single shot, 128 SPS,
// comparator disabled. Physical input is still limited by 3.3 V VDD.
constexpr uint16_t CONFIG = 0xE383;
constexpr uint32_t SAMPLE_MS = 100;
constexpr uint32_t CONVERSION_WAIT_MS = 12;
constexpr uint32_t CONVERSION_TIMEOUT_MS = 60;
}
OilPressureSensor OilPressure;

void OilPressureSensor::begin() {
    converting = good = false;
    actionAt = millis() - SAMPLE_MS;
}

bool OilPressureSensor::decode(int16_t raw, float& psi) {
    // ±4.096 V / 32768 = 125 uV per count. Divider 10k / 15k.
    const float volts = float(raw) * 0.000125f / 0.6f;
    // Allow modest sender/divider tolerances, but reject open/short/rail faults.
    if (volts < 0.4f || volts > 4.7f) return false;
    float p = (volts - 0.5f) * (150.0f / 4.0f);
    if (p < 0) p = 0;
    if (p > 150) p = 150;
    psi = p;
    return true;
}

bool OilPressureSensor::writeConfig() {
    Wire.beginTransmission(ADDRESS);
    Wire.write(uint8_t(1));
    Wire.write(uint8_t(CONFIG >> 8));
    Wire.write(uint8_t(CONFIG));
    return Wire.endTransmission() == 0;
}

bool OilPressureSensor::readRegister(uint8_t reg, uint16_t& value) {
    Wire.beginTransmission(ADDRESS);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDRESS, uint8_t(2)) != 2)
        return false;
    const uint8_t high = Wire.read();
    const uint8_t low = Wire.read();
    value = (uint16_t(high) << 8) | low;
    return true;
}

void OilPressureSensor::update(bool ioAllowed) {
    if (!ioAllowed) return; // No bus operations during timed relay outputs or OTA.
    const uint32_t now = millis();
    const uint32_t elapsed = now - actionAt;
    if (!converting) {
        if (elapsed < SAMPLE_MS) return;
        actionAt = now;
        converting = writeConfig();
        if (!converting) good = false;
        return;
    }
    if (elapsed < CONVERSION_WAIT_MS) return;
    if (elapsed > CONVERSION_TIMEOUT_MS) {
        converting = good = false;
        actionAt = now;
        return;
    }
    uint16_t config = 0;
    if (!readRegister(1, config) || (config & 0x7FFF) != (CONFIG & 0x7FFF)) {
        converting = good = false;
        actionAt = now;
        return;
    }
    if (!(config & 0x8000)) return; // Not ready; retry without blocking.
    uint16_t raw = 0;
    converting = false;
    if (!readRegister(0, raw) || !decode(static_cast<int16_t>(raw), pressure)) {
        good = false;
        return;
    }
    lastGood = now;
    good = true;
}
