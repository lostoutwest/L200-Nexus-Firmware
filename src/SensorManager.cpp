#include "../include/SensorManager.h"

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Preferences.h>
#include "../include/RelayManager.h"

#include "../include/Logger.h"
#include "../include/RGBManager.h"
#include "../include/VehicleController.h"

namespace
{
    constexpr uint8_t SENSOR_SDA = 25;
    constexpr uint8_t SENSOR_SCL = 26;
    constexpr float MOTION_DELTA_G = 0.18f;
    constexpr float MOTION_AXIS_G = 0.35f;
    constexpr float TILT_DELTA_DEG = 8.0f;
    constexpr float TILT_ANGLE_DEG = 18.0f;
    constexpr uint8_t MMA8452Q_WHO_AM_I = 0x0D;
    constexpr uint8_t MMA8452Q_OUT_X_MSB = 0x01;
    constexpr uint8_t MMA8452Q_XYZ_DATA_CFG = 0x0E;
    constexpr uint8_t MMA8452Q_CTRL_REG1 = 0x2A;
    constexpr uint8_t MMA8452Q_EXPECTED_ID = 0x2A;
}

SensorManager Sensors;

void SensorManager::begin()
{
    Wire.begin(SENSOR_SDA, SENSOR_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(20);
    Preferences prefs;
    if (prefs.begin("l200-tilt", true)) {
        TiltReference saved;
        if (prefs.getBytesLength("reference") == sizeof(saved) &&
            prefs.getBytes("reference", &saved, sizeof(saved)) == sizeof(saved) &&
            saved.valid()) {
            reference = saved;
            hasReference = true;
        }
        prefs.end();
    }
    uint8_t id = 0;
    for (uint8_t address : {uint8_t(0x1C), uint8_t(0x1D)})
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
    Log.info(String("[SENSOR] MMA8452Q ready at 0x") + String(sensorAddress, HEX));
}

void SensorManager::update()
{
    if (uint32_t(millis() - lastUpdate) < 20) return;
    lastUpdate = millis();
    if (!sensorAvailable || !readAcceleration(Vehicle.state().accelX, Vehicle.state().accelY, Vehicle.state().accelZ))
        return;

    selectMode();
    float x = Vehicle.state().accelX;
    float y = Vehicle.state().accelY;
    float z = Vehicle.state().accelZ;
    if (hasReference) reference.rotate(x, y, z);
    const float magnitude = sqrtf(x * x + y * y + z * z);

    Vehicle.state().pitch = atan2f(x, sqrtf(y * y + z * z)) * 57.2957795f;
    Vehicle.state().roll = atan2f(y, sqrtf(x * x + z * z)) * 57.2957795f;

    Vehicle.state().motionDetected =
        fabsf(magnitude - previousMagnitude) >= MOTION_DELTA_G ||
        fabsf(x) >= MOTION_AXIS_G ||
        fabsf(y) >= MOTION_AXIS_G ||
        fabsf(z - 1.0f) >= MOTION_AXIS_G;

    Vehicle.state().tiltDetected =
        fabsf(Vehicle.state().pitch - previousPitch) >= TILT_DELTA_DEG ||
        fabsf(Vehicle.state().roll - previousRoll) >= TILT_DELTA_DEG ||
        fabsf(Vehicle.state().pitch) >= TILT_ANGLE_DEG ||
        fabsf(Vehicle.state().roll) >= TILT_ANGLE_DEG;

    if (currentMode == SensorMode::LOCKED && (Vehicle.state().motionDetected || Vehicle.state().tiltDetected))
    {
        Vehicle.state().tamperDetected = true;
        Lighting.setScene(RGBScene::ALARM);
    }
    else if (currentMode != SensorMode::LOCKED)
    {
        if (Vehicle.state().tamperDetected) Lighting.setScene(RGBScene::IDLE);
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
        const uint8_t high = Wire.read();
        const uint8_t low = Wire.read();
        int16_t raw = static_cast<int16_t>((uint16_t(high) << 8) | low);
        return raw >> 4;
    };
    x = readAxis() * 0.0009765625f;
    y = readAxis() * 0.0009765625f;
    z = readAxis() * 0.0009765625f;
    return true;
}

// Commands are dispatched in the main loop. Only sample while no timed relay
// output is active, so this bounded commissioning operation cannot extend a pulse.
bool SensorManager::calibrateTilt() {
    if (Vehicle.state().ignition || Vehicle.state().engineRunning ||
        Relays.starterActive() || Relays.lockPulseActive() || Relays.unlockPulseActive()) {
        calibrationResult = "interlock"; return false;
    }
    if (!sensorAvailable) { calibrationResult = "sensor_unavailable"; return false; }
    TiltSamples samples;
    for (unsigned i=0; i<32; ++i) {
        float x,y,z;
        if (!readAcceleration(x,y,z)) {
            calibrationResult = "insufficient_samples"; return false;
        }
        if (!samples.add(x,y,z)) {
            calibrationResult = "not_stationary"; return false;
        }
        delay(20);
    }
    if (!samples.stable()) { calibrationResult = "not_stationary"; return false; }
    const TiltReference candidate = samples.average();
    if (!candidate.valid()) { calibrationResult = "not_stationary"; return false; }
    Preferences prefs;
    if (!prefs.begin("l200-tilt", false)) {
        calibrationResult = "save_failed"; return false;
    }
    const bool saved = prefs.putBytes("reference", &candidate, sizeof(candidate)) == sizeof(candidate);
    TiltReference checked;
    const bool verified = saved &&
        prefs.getBytes("reference", &checked, sizeof(checked)) == sizeof(checked) &&
        checked.valid() && checked.x==candidate.x && checked.y==candidate.y && checked.z==candidate.z;
    prefs.end();
    if (!verified) { calibrationResult = "save_failed"; return false; }
    reference = candidate;
    hasReference = true;
    previousPitch = previousRoll = 0;
    previousMagnitude = sqrtf(candidate.x*candidate.x+candidate.y*candidate.y+candidate.z*candidate.z);
    Vehicle.state().pitch = Vehicle.state().roll = 0;
    Vehicle.state().motionDetected = Vehicle.state().tiltDetected = false;
    calibrationResult = "ok";
    return true;
}
