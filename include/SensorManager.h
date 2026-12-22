#pragma once

#include <Arduino.h>
#include "TiltCalibration.h"

enum class SensorMode : uint8_t
{
    LOCKED = 0,
    UNLOCKED = 1,
    DRIVING = 2
};

class SensorManager
{
public:
    void begin();
    void update();

    bool calibrateTilt();
    const char* calibrationStatus() const { return calibrationResult; }
    bool calibrated() const { return hasReference; }
    bool fresh() const { return sampled && millis() - lastUpdate < 500; }
    bool impactDetected() const { return fresh() && impact; }
    bool available() const;
    SensorMode mode() const;

private:
    bool readRegister(uint8_t reg, uint8_t& value);
    bool writeRegister(uint8_t reg, uint8_t value);
    bool readAcceleration(float& x, float& y, float& z);
    void selectMode();

    TiltReference reference;
    bool hasReference = false;
    const char* calibrationResult = "not_attempted";
    bool sampled = false;
    bool impact = false;
    unsigned long lastAttempt = 0;
    bool sensorAvailable = false;
    uint8_t sensorAddress = 0x1C;
    SensorMode currentMode = SensorMode::LOCKED;
    float previousX = 0.0f;
    float previousY = 0.0f;
    float previousZ = 1.0f;
    float previousMagnitude = 1.0f;
    float previousPitch = 0.0f;
    float previousRoll = 0.0f;
    unsigned long lastUpdate = 0;
};

extern SensorManager Sensors;
