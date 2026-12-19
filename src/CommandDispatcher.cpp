#include "../include/CommandDispatcher.h"
#include "../include/VehicleController.h"
#include "../include/RelayManager.h"
#include "../include/OTAManager.h"
#include "../include/SensorManager.h"
bool dispatchCommand(const String& command) {
    if (command == "STATUS") return true;
    if (OTA.busy()) return false;
    if (command == "CALIBRATE_TILT") return Sensors.calibrateTilt();
    if (command == "LOCK") return Vehicle.lock() != VehicleEvent::NONE;
    if (command == "LOCK_SILENT") return Vehicle.lock(false) != VehicleEvent::NONE;
    if (command == "UNLOCK") return Vehicle.unlock() != VehicleEvent::NONE;
    if (command == "IGNITION_ON") { Vehicle.ignitionOn(); return true; }
    if (command == "IGNITION_OFF" || command == "STOP_ENGINE") { Vehicle.stopEngine(); return true; }
    if (command == "START_ENGINE") {
        if (Relays.starterActive()) return false;
        Vehicle.startEngine();
        return Relays.starterActive();
    }
    if (command == "HEADLIGHT_ON") { Vehicle.headlights(true); return true; }
    if (command == "HEADLIGHT_OFF") { Vehicle.headlights(false); return true; }
    if (command == "HORN") return Vehicle.horn();
    if (command == "ALARM_ARM") return Vehicle.armAlarm();
    if (command == "ALARM_DISARM") { Vehicle.disarmAlarm(); return true; }
    return false;
}
