#include <Arduino.h>
#include "../include/Config.h"
#include "../include/SystemManager.h"
#include "../include/RelayManager.h"
#include "../include/Logger.h"
#include "../include/VehicleController.h"
#include "../include/RGBManager.h"
#include "../include/BLEManager.h"
#include "../include/WiFiManager.h"
#include "../include/FaultManager.h"
#include "../include/OTAManager.h"
#include "../include/SecurityManager.h"
#include "../include/SensorManager.h"
#include "../include/CabinProbe.h"
#include "../include/OilPressure.h"

SystemManager System;

void SystemManager::begin()
{
    Serial.begin(115200);
    delay(50);
    Log.begin();
    Log.banner();
    Log.info("System Manager Started");
    Log.info("Initialising...");

    Lighting.begin();
    Lighting.setScene(RGBScene::BOOT);
    Vehicle.begin();

    Sensors.begin();
    Cabin.begin(PIN_CABIN_TEMPERATURE);
    OilPressure.begin();

    Security.begin();
    BLE.begin();
    WiFiInterface.begin();
    Faults.begin();
    OTA.begin();

    Log.info("System Ready");
    Lighting.setScene(RGBScene::IDLE);
    initialised = true;
}

void SystemManager::update()
{
    if (!initialised)
        return;

    Vehicle.update();
    Sensors.update();
    Lighting.update();
    Relays.update();
    BLE.update();
    WiFiInterface.update();
    Faults.update();
    OTA.update();
    Security.update();
    const bool ioAllowed = !OTA.busy() && !Relays.lockPulseActive() &&
        !Relays.unlockPulseActive() && !Relays.starterActive() && !Relays.hornActive();
    Cabin.update(ioAllowed);
    OilPressure.update(ioAllowed);
}
