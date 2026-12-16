#include "../include/CommandDispatcher.h"
#include "../include/VehicleController.h"
#include "../include/RelayManager.h"
bool dispatchCommand(const String& command) {
    if (command == "LOCK") return Vehicle.lock() != VehicleEvent::NONE;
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
    return false;
}
