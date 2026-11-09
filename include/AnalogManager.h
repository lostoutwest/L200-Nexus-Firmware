#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

class AnalogManager
{
public:
    void begin();
    void update();
    void appendJson(JsonDocument& doc, bool full) const;

private:
    void updateAds();
    void updateReferenceProbe();
    void updateBattery();
    bool adsWrite(uint8_t channel);
    bool adsReady();
    bool adsRead(int16_t& raw);
    void processChannel(uint8_t channel, float volts);

    bool adsPresent = false;
    bool converting = false;
    bool haveBatterySample = false;
    uint8_t channel = 0;
    unsigned long conversionStart = 0;
    unsigned long lastAdsRetry = 0;
    unsigned long lastBatterySample = 0;
    unsigned long lastProbeRequest = 0;
    float filtered[3] = {0.0f, 0.0f, 0.0f};
    bool haveSample[3] = {false, false, false};
};

extern AnalogManager Analog;
