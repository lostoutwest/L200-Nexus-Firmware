#include "../include/CabinProbe.h"
#include <math.h>
CabinProbe Cabin;

void CabinProbe::begin(uint8_t pin) {
    wire.begin(pin);
    found = converting = good = false;
    actionAt = millis() - 2000;
}
void CabinProbe::lost() {
    found = converting = good = false;
    actionAt = millis();
}
void CabinProbe::update(bool ioAllowed) {
    if (!ioAllowed) return; // Never extend an active timed relay pulse.
    const uint32_t now = millis();
    if (!found) {
        if (uint32_t(now - actionAt) < 2000) return;
        actionAt = now;
        wire.reset_search();
        if (!wire.search(address) || address[0] != 0x28 ||
            OneWire::crc8(address, 7) != address[7]) return;
        if (!wire.reset()) return;
        wire.select(address);
        wire.write(0xB4); // READ POWER SUPPLY: reject parasite-power wiring.
        if (!wire.read_bit()) return;
        found = true;
    }
    if (!converting) {
        if (!wire.reset()) { lost(); return; }
        wire.select(address);
        wire.write(0x44, 0); // CONVERT T; data line released, probe uses its VDD.
        converting = true;
        actionAt = now;
        return;
    }
    if (uint32_t(now - actionAt) < 800) return; // 12-bit conversion max 750 ms.
    if (!wire.read_bit() || !wire.reset()) { lost(); return; }
    wire.select(address);
    wire.write(0xBE); // READ SCRATCHPAD
    uint8_t bytes[9];
    wire.read_bytes(bytes, sizeof(bytes));
    if (OneWire::crc8(bytes, 8) != bytes[8] ||
        (bytes[4] & 0x9F) != 0x1F) { lost(); return; }
    int16_t raw = int16_t((uint16_t(bytes[1]) << 8) | bytes[0]);
    const uint8_t resolution = (bytes[4] >> 5) & 3;
    if (resolution < 3) raw &= int16_t(~((1 << (3 - resolution)) - 1));
    const float value = raw / 16.0f;
    if (!isfinite(value) || value < -55 || value > 125) { lost(); return; }
    // Suppress the DS18B20 power-on 85 C sentinel for this cabin channel.
    if (raw == 0x0550) { lost(); return; }
    temperature = value;
    lastGood = now;
    good = true;
    converting = false;
}
