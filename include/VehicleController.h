#pragma once

#include <Arduino.h>
#include "VehicleState.h"
#include "VehicleEvent.h"
#include "AlarmPolicy.h"

class VehicleController
{
public:

    void begin();

    void update();

    //-------------------------------------------------
    // Vehicle Functions
    //-------------------------------------------------

    VehicleEvent lock(bool arm = true);

    VehicleEvent unlock();

    VehicleEvent ignitionOn();

    VehicleEvent ignitionOff();

    VehicleEvent startEngine();

    VehicleEvent stopEngine();

    VehicleEvent headlights(bool state);
    bool horn();
    bool armAlarm();
    bool alarmIsActive() const { return alarm.active; }
    void disarmAlarm();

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

private:

    VehicleState vehicle;
    uint32_t lastCrank = 0;
    bool attemptedCrank = false;
    AlarmPolicy alarm;
};

extern VehicleController Vehicle;