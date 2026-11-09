#include "../include/SensorManager.h"

#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <math.h>

#include "../include/Config.h"
#include "../include/Logger.h"
#include "../include/RGBManager.h"
#include "../include/VehicleController.h"

namespace
{
    constexpr uint8_t MMA8452Q_WHO_AM_I = 0x0D;
    constexpr uint8_t MMA8452Q_OUT_X_MSB = 0x01;
    constexpr uint8_t MMA8452Q_XYZ_DATA_CFG = 0x0E;
    constexpr uint8_t MMA8452Q_CTRL_REG1 = 0x2A;
    constexpr uint8_t MMA8452Q_EXPECTED_ID = 0x2A;

    struct TiltOffsets
    {
        float pitch;
        float roll;
    };
}

SensorManager Sensors;

void SensorManager::begin()
{
    Wire.begin(PIN_TILT_SDA, PIN_TILT_SCL);
    Wire.setClock(400000);

    uint8_t id = 0;
    for (uint8_t address : {uint8_t(MMA8452Q_ADDRESS_LOW), uint8_t(MMA8452Q_ADDRESS_HIGH)})
    {
        sensorAddress = address;
        if (readRegister(MMA8452Q_WHO_AM_I, id) && id == MMA8452Q_EXPECTED_ID)
        {
            sensorAvailable = true;
            break;
        }
    }

    if (!sensorAvailable)
    {
        Log.warning("[SENSOR] MMA8452Q not detected at 0x1C or 0x1D");
        return;
    }

    writeRegister(MMA8452Q_CTRL_REG1, 0x00);
    writeRegister(MMA8452Q_XYZ_DATA_CFG, 0x00);
    writeRegister(MMA8452Q_CTRL_REG1, 0x11);
    lastUpdate = millis();

    Preferences prefs;
    if (prefs.begin("tilt", true))
    {
        TiltOffsets saved{};
        if (prefs.getBytesLength("offsets") == sizeof(saved) &&
            prefs.getBytes("offsets", &saved, sizeof(saved)) == sizeof(saved))
        {
            pitchOffset = saved.pitch;
            rollOffset = saved.roll;
        }
        prefs.end();
    }
    else
    {
        Log.warning("[SENSOR] Could not load saved tilt calibration");
    }

    Log.info(String("[SENSOR] MMA8452Q ready at 0x") + String(sensorAddress, HEX));
}

bool SensorManager::calibrate()
{
    if (!sensorAvailable)
    {
        lastCalibrationStatus = "sensor_unavailable";
        Log.warning("[SENSOR] Tilt calibration failed: MMA8452Q unavailable");
        return false;
    }

    float sumPitch = 0.0f;
    float sumRoll = 0.0f;
    uint8_t samples = 0;
    for (uint8_t i = 0; i < 16; ++i)
    {
        float x, y, z;
        if (readAcceleration(x, y, z))
        {
            sumPitch += atan2f(x, sqrtf(y * y + z * z)) * 57.2957795f;
            sumRoll += atan2f(y, sqrtf(x * x + z * z)) * 57.2957795f;
            ++samples;
        }
        delay(10);
    }
    if (samples < 8)
    {
        lastCalibrationStatus = "sampling_failed";
        Log.warning("[SENSOR] Tilt calibration failed: too few samples");
        return false;
    }

    const TiltOffsets offsets{sumPitch / samples, sumRoll / samples};
    Preferences prefs;
    if (!prefs.begin("tilt", false))
    {
        lastCalibrationStatus = "save_failed";
        Log.error("[SENSOR] Tilt calibration failed: preferences unavailable");
        return false;
    }
    const bool saved = prefs.putBytes("offsets", &offsets, sizeof(offsets)) == sizeof(offsets);
    prefs.end();
    if (!saved)
    {
        lastCalibrationStatus = "save_failed";
        Log.error("[SENSOR] Tilt calibration failed: could not save offsets");
        return false;
    }

    pitchOffset = offsets.pitch;
    rollOffset = offsets.roll;
    Vehicle.state().pitch = 0.0f;
    Vehicle.state().roll = 0.0f;
    previousPitch = 0.0f;
    previousRoll = 0.0f;
    previousMagnitude = 1.0f;
    Vehicle.state().tiltDetected = false;
    Vehicle.state().tamperDetected = false;
    lastCalibrationStatus = "ok";
    Log.info(String("[SENSOR] Tilt calibrated, offsets pitch=") +
             String(pitchOffset, 2) + " roll=" + String(rollOffset, 2));
    return true;
}

void SensorManager::update()
{
    if (!sensorAvailable || !readAcceleration(Vehicle.state().accelX, Vehicle.state().accelY, Vehicle.state().accelZ))
        return;

    selectMode();

    const float x = Vehicle.state().accelX;
    const float y = Vehicle.state().accelY;
    const float z = Vehicle.state().accelZ;
    const float magnitude = sqrtf(x * x + y * y + z * z);

    Vehicle.state().pitch = atan2f(x, sqrtf(y * y + z * z)) * 57.2957795f - pitchOffset;
    Vehicle.state().roll = atan2f(y, sqrtf(x * x + z * z)) * 57.2957795f - rollOffset;

    Vehicle.state().motionDetected =
        fabsf(magnitude - previousMagnitude) >= TILT_MOTION_DELTA_G ||
        fabsf(x) >= TILT_MOTION_AXIS_G ||
        fabsf(y) >= TILT_MOTION_AXIS_G ||
        fabsf(z - 1.0f) >= TILT_MOTION_AXIS_G;

    Vehicle.state().tiltDetected =
        fabsf(Vehicle.state().pitch - previousPitch) >= TILT_DELTA_DEG ||
        fabsf(Vehicle.state().roll - previousRoll) >= TILT_DELTA_DEG ||
        fabsf(Vehicle.state().pitch) >= TILT_DANGER_DEG ||
        fabsf(Vehicle.state().roll) >= TILT_DANGER_DEG;

    if (currentMode == SensorMode::LOCKED && (Vehicle.state().motionDetected || Vehicle.state().tiltDetected))
    {
        Vehicle.state().tamperDetected = true;
        Lighting.setScene(RGBScene::ALARM);
    }
    else if (currentMode != SensorMode::LOCKED)
    {
        Vehicle.state().tamperDetected = false;
    }

    previousMagnitude = magnitude;
    previousPitch = Vehicle.state().pitch;
    previousRoll = Vehicle.state().roll;
    lastUpdate = millis();
}

void SensorManager::selectMode()
{
    if (Vehicle.state().engineRunning || Vehicle.state().ignition)
        currentMode = SensorMode::DRIVING;
    else if (Vehicle.state().locked)
        currentMode = SensorMode::LOCKED;
    else
        currentMode = SensorMode::UNLOCKED;

    Vehicle.state().sensorMode = static_cast<uint8_t>(currentMode);
}

bool SensorManager::available() const { return sensorAvailable; }
SensorMode SensorManager::mode() const { return currentMode; }
const char* SensorManager::calibrationStatus() const { return lastCalibrationStatus; }

bool SensorManager::readRegister(uint8_t reg, uint8_t& value)
{
    Wire.beginTransmission(sensorAddress);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(sensorAddress, uint8_t(1)) != 1)
        return false;

    value = Wire.read();
    return true;
}

bool SensorManager::writeRegister(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(sensorAddress);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

bool SensorManager::readAcceleration(float& x, float& y, float& z)
{
    Wire.beginTransmission(sensorAddress);
    Wire.write(MMA8452Q_OUT_X_MSB);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(sensorAddress, uint8_t(6)) != 6)
        return false;

    auto readAxis = []() -> int16_t
    {
        int16_t raw = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        return raw >> 4;
    };

    x = readAxis() * 0.0009765625f;
    y = readAxis() * 0.0009765625f;
    z = readAxis() * 0.0009765625f;
    return true;
}
