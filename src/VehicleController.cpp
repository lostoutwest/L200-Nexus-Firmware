#include "../include/VehicleController.h"
#include "../include/VehicleEvent.h"
#include "../include/RelayManager.h"
#include "../include/RGBManager.h"
#include <ArduinoJson.h>
#include "../include/Config.h"
#include "../include/SecurityManager.h"
#include "../include/SensorManager.h"

VehicleController Vehicle;

void VehicleController::begin()
{
    vehicle.locked = true;
    vehicle.ignition = false;
    vehicle.engineRunning = false;
    vehicle.headlights = false;
    vehicle.bleConnected = false;
    pinMode(PIN_ENGINE_RUNNING, INPUT); // GPIO34 requires external bias and conditioning.
#if PIN_NEUTRAL_SAFE >= 0 && PIN_CLUTCH_SAFE >= 0
    pinMode(PIN_NEUTRAL_SAFE, INPUT_PULLUP);
    pinMode(PIN_CLUTCH_SAFE, INPUT_PULLUP);
#endif
}

void VehicleController::update() {
#if ENGINE_SIGNAL_VERIFIED
    vehicle.engineRunning = digitalRead(PIN_ENGINE_RUNNING) == ENGINE_RUNNING_ACTIVE;
#endif
    if (vehicle.engineRunning) Relays.cancelStarter();
#if PIN_NEUTRAL_SAFE >= 0 && PIN_CLUTCH_SAFE >= 0
    if (digitalRead(PIN_NEUTRAL_SAFE) != INTERLOCK_SAFE_LEVEL ||
        digitalRead(PIN_CLUTCH_SAFE) != INTERLOCK_SAFE_LEVEL) Relays.cancelStarter();
#endif
}

VehicleEvent VehicleController::lock()
{
    if (Relays.lockPulseActive() || Relays.unlockPulseActive()) return VehicleEvent::NONE;
    Relays.lock();
    vehicle.locked = true;
    return VehicleEvent::LOCKED;
}

VehicleEvent VehicleController::unlock()
{
    if (Relays.lockPulseActive() || Relays.unlockPulseActive()) return VehicleEvent::NONE;
    Relays.unlock();
    Lighting.setScene(RGBScene::IDLE);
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
    Relays.cancelStarter();
    if (!vehicle.ignition) return VehicleEvent::NONE;
    Relays.ignitionOff();
    vehicle.ignition = false;
    return VehicleEvent::IGNITION_OFF;
}

VehicleEvent VehicleController::startEngine()
{
#if !REMOTE_START_ENABLED || !ENGINE_SIGNAL_VERIFIED || PIN_NEUTRAL_SAFE < 0 || PIN_CLUTCH_SAFE < 0
    return VehicleEvent::NONE;
#else
    update();
    if (!vehicle.ignition || vehicle.engineRunning || Relays.starterActive() ||
        digitalRead(PIN_NEUTRAL_SAFE) != INTERLOCK_SAFE_LEVEL ||
        digitalRead(PIN_CLUTCH_SAFE) != INTERLOCK_SAFE_LEVEL ||
        (attemptedCrank && millis() - lastCrank < ENGINE_RETRY_DELAY))
        return VehicleEvent::NONE;
    attemptedCrank = true;
    lastCrank = millis();
    Relays.starter(); // Bounded by STARTER_TIME; never automatically retry.
    return VehicleEvent::NONE; // Acceptance is reported through cranking, not ENGINE_STARTED.
#endif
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

String VehicleController::json()
{
    JsonDocument doc;
    doc["locked"] = vehicle.locked;
    doc["ignition"] = vehicle.ignition;
    doc["engine"] = vehicle.engineRunning;
    doc["headlights"] = vehicle.headlights;
    doc["battery"] = nullptr;
    doc["coolant"] = nullptr;
    doc["battery_valid"] = false;
    doc["coolant_valid"] = false;
    doc["engine_valid"] = bool(ENGINE_SIGNAL_VERIFIED);
    doc["cranking"] = Relays.starterActive();
    doc["remote_start_enabled"] = bool(REMOTE_START_ENABLED && ENGINE_SIGNAL_VERIFIED && PIN_NEUTRAL_SAFE >= 0 && PIN_CLUTCH_SAFE >= 0);
    doc["protocol"] = 2;
    doc["firmware"] = FW_VERSION;
    doc["firmwareVersion"] = FW_VERSION;
    doc["tiltCalibrationSupported"] = true;
    doc["mma8452qAvailable"] = Sensors.available();
    doc["tiltValid"] = Sensors.available();
    doc["tiltCalibrated"] = Sensors.calibrated();
    doc["tiltCalibrationStatus"] = Sensors.calibrationStatus();
    doc["tiltPitch"] = vehicle.pitch;
    doc["tiltRoll"] = vehicle.roll;
    doc["nonce"] = Security.nonce();
    doc["ble"] = vehicle.bleConnected;
    doc["motionDetected"] = vehicle.motionDetected;
    doc["pitch"] = vehicle.pitch;
    doc["roll"] = vehicle.roll;
    doc["tiltDetected"] = vehicle.tiltDetected;
    doc["tamperDetected"] = vehicle.tamperDetected;

    String output;
    serializeJson(doc, output);
    return output;
}
