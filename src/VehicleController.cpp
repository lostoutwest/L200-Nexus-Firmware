#include "../include/VehicleController.h"

#include <stdio.h>
#include <stdlib.h>
#include "../include/VehicleEvent.h"
#include "../include/RelayManager.h"
#include "../include/RGBManager.h"
#include "../include/SensorManager.h"
#include "../include/AnalogManager.h"
#include "../include/Config.h"
#include <ArduinoJson.h>
#include <math.h>

VehicleController Vehicle;

void VehicleController::begin()
{
    vehicle.locked = true;
    vehicle.ignition = false;
    vehicle.engineRunning = false;
    vehicle.headlights = false;
    vehicle.bleConnected = false;
    vehicle.batteryVoltage = 0.0f;
    vehicle.batteryVoltageValid = false;
}

void VehicleController::update() {}

VehicleEvent VehicleController::lock()
{
    Relays.lock();
    vehicle.locked = true;
    return VehicleEvent::LOCKED;
}

VehicleEvent VehicleController::unlock()
{
    Relays.unlock();
    vehicle.locked = false;
    vehicle.tamperDetected = false;
    return VehicleEvent::UNLOCKED;
}

VehicleEvent VehicleController::ignitionOn()
{
    if (vehicle.ignition) return VehicleEvent::NONE;
    Relays.ignitionOn();
    vehicle.ignition = true;
    return VehicleEvent::IGNITION_ON;
}

VehicleEvent VehicleController::ignitionOff()
{
    if (!vehicle.ignition) return VehicleEvent::NONE;
    Relays.ignitionOff();
    vehicle.ignition = false;
    vehicle.engineRunning = false;
    return VehicleEvent::IGNITION_OFF;
}

VehicleEvent VehicleController::startEngine()
{
    if (!vehicle.ignition || vehicle.engineRunning || Relays.starterActive())
        return VehicleEvent::NONE;
    Relays.starter();
    vehicle.engineRunning = true;
    return VehicleEvent::ENGINE_STARTED;
}

VehicleEvent VehicleController::stopEngine()
{
    ignitionOff();
    return VehicleEvent::ENGINE_STOPPED;
}

VehicleEvent VehicleController::headlights(bool state)
{
    Relays.headlights(state);
    vehicle.headlights = state;
    return state ? VehicleEvent::HEADLIGHTS_ON : VehicleEvent::HEADLIGHTS_OFF;
}

void VehicleController::setBLEConnected(bool state) { vehicle.bleConnected = state; }
bool VehicleController::bleConnected() const { return vehicle.bleConnected; }
VehicleState& VehicleController::state() { return vehicle; }

bool VehicleController::execute(String command)
{
    command.trim();
    command.toUpperCase();

    if (command == "STATUS") return true;
    if (command == "LOCK") return lock() != VehicleEvent::NONE;
    if (command == "UNLOCK") return unlock() != VehicleEvent::NONE;
    if (command == "IGNITION_ON") return ignitionOn() != VehicleEvent::NONE;
    if (command == "IGNITION_OFF" || command == "STOP_ENGINE")
        return ignitionOff() != VehicleEvent::NONE;
    if (command == "START_ENGINE") return startEngine() != VehicleEvent::NONE;
    if (command == "HEADLIGHT_ON") return headlights(true) != VehicleEvent::NONE;
    if (command == "HEADLIGHT_OFF") return headlights(false) != VehicleEvent::NONE;

    if (command == "CALIBRATE_TILT")
    {
        if (vehicle.ignition || vehicle.engineRunning) return false;
        return Sensors.calibrate();
    }

    if (command == "RGB AUTO")
    {
        Lighting.setAuto();
        return true;
    }

    if (command == "RGB OFF")
    {
        if (vehicle.ignition || vehicle.engineRunning) return false;
        Lighting.setOff();
        return true;
    }

    if (command.startsWith("RGB COLOR "))
    {
        if (vehicle.ignition || vehicle.engineRunning) return false;
        int red, green, blue;
        char trailing;
        if (sscanf(command.c_str(), "RGB COLOR %d %d %d %c",
                   &red, &green, &blue, &trailing) != 3 ||
            red < 0 || red > 255 || green < 0 || green > 255 ||
            blue < 0 || blue > 255)
            return false;
        Lighting.setColor(red, green, blue);
        return true;
    }

    if (command.startsWith("RGB EFFECT "))
    {
        if (vehicle.ignition || vehicle.engineRunning) return false;
        return Lighting.setEffect(command.substring(11));
    }

    if (command.startsWith("RGB BRIGHTNESS "))
    {
        if (vehicle.ignition || vehicle.engineRunning) return false;
        const char* valueText = command.c_str() + 15;
        char* end = nullptr;
        const long value = strtol(valueText, &end, 10);
        if (end == valueText || *end != '\0' || value < 0 ||
            value > RGB_MAX_BRIGHTNESS)
            return false;
        Lighting.setBrightness(static_cast<uint8_t>(value));
        return true;
    }

    if (command.startsWith("RGB SPEED "))
    {
        if (vehicle.ignition || vehicle.engineRunning) return false;
        const char* valueText = command.c_str() + 10;
        char* end = nullptr;
        const long value = strtol(valueText, &end, 10);
        if (end == valueText || *end != '\0' || value < 1 || value > 10)
            return false;
        Lighting.setSpeed(static_cast<uint8_t>(value));
        return true;
    }

    return false;
}

String VehicleController::jsonCompact()
{
    JsonDocument doc;

    const bool tiltValid = Sensors.available();
    const float absoluteTilt = fmaxf(fabsf(vehicle.pitch), fabsf(vehicle.roll));
    const char* tiltStatus = "unavailable";
    if (tiltValid)
    {
        if (absoluteTilt >= TILT_DANGER_DEG) tiltStatus = "danger";
        else if (absoluteTilt >= TILT_WARNING_DEG) tiltStatus = "warning";
        else tiltStatus = "safe";
    }

    doc["locked"] = vehicle.locked;
    doc["ignition"] = vehicle.ignition;
    doc["engine"] = vehicle.engineRunning;
    doc["headlights"] = vehicle.headlights;
    doc["tiltPitch"] = serialized(String(vehicle.pitch, 1));
    doc["tiltRoll"] = serialized(String(vehicle.roll, 1));
    doc["tiltValid"] = tiltValid;
    doc["tiltStatus"] = tiltStatus;
    doc["tiltCalibrationStatus"] = Sensors.calibrationStatus();

    String output;
    serializeJson(doc, output);
    return output;
}

String VehicleController::sensorJsonCompact()
{
    JsonDocument doc;
    Analog.appendJson(doc, false);

    String output;
    serializeJson(doc, output);
    return output;
}

String VehicleController::json()
{
    JsonDocument doc;

    const bool tiltValid = Sensors.available();
    const float absoluteTilt = fmaxf(fabsf(vehicle.pitch), fabsf(vehicle.roll));

    const char* tiltStatus = "unavailable";
    if (tiltValid)
    {
        if (absoluteTilt >= TILT_DANGER_DEG)
            tiltStatus = "danger";
        else if (absoluteTilt >= TILT_WARNING_DEG)
            tiltStatus = "warning";
        else
            tiltStatus = "safe";
    }

    doc["firmware"] = FW_VERSION;
    doc["hardware"] = HW_REVISION;
    doc["locked"] = vehicle.locked;
    doc["ignition"] = vehicle.ignition;
    doc["engine"] = vehicle.engineRunning;
    doc["headlights"] = vehicle.headlights;
    Analog.appendJson(doc, true);
    if (vehicle.intakeCoolant.valid)
        doc["coolant"] = vehicle.intakeCoolant.value;
    else
        doc["coolant"] = nullptr;
    doc["ble"] = vehicle.bleConnected;

    // Canonical fields expected by L200-Nexus-App.
    doc["tiltPitch"] = vehicle.pitch;
    doc["tiltRoll"] = vehicle.roll;
    doc["tiltValid"] = tiltValid;
    doc["tiltStatus"] = tiltStatus;
    doc["tiltCalibrationStatus"] = Sensors.calibrationStatus();

    // Legacy/raw telemetry retained for compatibility and diagnostics.
    doc["pitch"] = vehicle.pitch;
    doc["roll"] = vehicle.roll;
    doc["motionDetected"] = vehicle.motionDetected;
    doc["accelX"] = vehicle.accelX;
    doc["accelY"] = vehicle.accelY;
    doc["accelZ"] = vehicle.accelZ;
    doc["tiltDetected"] = vehicle.tiltDetected;
    doc["tamperDetected"] = vehicle.tamperDetected;
    doc["sensorMode"] = vehicle.sensorMode == 0 ? "LOCKED" : vehicle.sensorMode == 1 ? "UNLOCKED" : "DRIVING";

    String output;
    serializeJson(doc, output);
    return output;
}
