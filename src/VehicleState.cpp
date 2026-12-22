#include "../include/VehicleState.h"

void VehicleState::reset()
{
    bleConnected = false;
    wifiConnected = false;

    locked = true;

    ignition = false;

    engineRunning = false;

    headlights = false;

    accessories = false;

    horn = false;

    batteryVoltage = 0.0f;

    coolantTemperature = 0.0f;

    oilPressure = 0.0f;

    rpm = 0;

    ambientLight = 0.0f;

    motionDetected = false;

    accelX = 0.0f;
    accelY = 0.0f;
    accelZ = 0.0f;
    pitch = 0.0f;
    roll = 0.0f;
    tiltDetected = false;
    tamperDetected = false;
    sensorMode = 0;

    // Reset diagnostics to base values
    diagnostics.bootCount = 0;
    diagnostics.uptimeMs = 0;
    diagnostics.faultCount = 0;
}
