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

    batteryVoltageValid = false;

    coolantTemperature = 0.0f;

    oilPressure = 0.0f;

    intakeCoolant = SensorReading{};
    waterPumpCoolant = SensorReading{};
    oilPressureSensor = SensorReading{};
    coolantReference = SensorReading{};
    adsPresent = false;

    rpm = 0;

    ambientLight = 0.0f;

    motionDetected = false;

    // Reset diagnostics to base values
    diagnostics.bootCount = 0;
    diagnostics.uptimeMs = 0;
    diagnostics.faultCount = 0;
}
