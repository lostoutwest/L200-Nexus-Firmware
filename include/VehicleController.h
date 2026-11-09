#pragma once

#include <Arduino.h>
#include "VehicleState.h"
#include "VehicleEvent.h"

class VehicleController
{
public:

    void begin();

    void update();

    //-------------------------------------------------
    // Vehicle Functions
    //-------------------------------------------------

    VehicleEvent lock();

    VehicleEvent unlock();

    VehicleEvent ignitionOn();

    VehicleEvent ignitionOff();

    VehicleEvent startEngine();

    VehicleEvent stopEngine();

    VehicleEvent headlights(bool state);

    //-------------------------------------------------
    // BLE
    //-------------------------------------------------

    void setBLEConnected(bool state);

    bool bleConnected() const;

    //-------------------------------------------------
    // Status
    //-------------------------------------------------

    VehicleState& state();

    String json();

    // Short payload that fits a single BLE notification.
    String jsonCompact();
    String sensorJsonCompact();

    // Shared command handler for BLE and WiFi. Returns false if unknown/rejected.
    bool execute(String command);

private:

    VehicleState vehicle;
};

extern VehicleController Vehicle;