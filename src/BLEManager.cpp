#include "../include/BLEManager.h"

#include "../include/VehicleController.h"
#include "../include/Config.h"
#include "../include/Logger.h"
#include <ArduinoJson.h>

BLEManager BLE;

//======================================================
// Server Callbacks
//======================================================

class ServerCallbacks : public NimBLEServerCallbacks
{
    void onConnect(NimBLEServer* server,
                   NimBLEConnInfo& connInfo) override
    {
        Vehicle.setBLEConnected(true);

        Log.info("[BLE] Client Connected");
    }

    void onDisconnect(NimBLEServer* server,
                      NimBLEConnInfo& connInfo,
                      int reason) override
    {
        Vehicle.setBLEConnected(false);

        Log.info("[BLE] Client Disconnected");

        NimBLEDevice::getAdvertising()->start();
    }
};

//======================================================
// Command Characteristic
//======================================================

class CommandCallbacks : public NimBLECharacteristicCallbacks
{
    void onWrite(NimBLECharacteristic* characteristic,
                 NimBLEConnInfo& connInfo) override
    {
        std::string value = characteristic->getValue();

        if(value.empty())
            return;

        String cmd = String(value.c_str());

        cmd.trim();

        cmd.toUpperCase();

        Log.info("[BLE] RX : " + cmd);

        //------------------------------------------------

        if(!Vehicle.execute(cmd))
            Log.info("[BLE] Command rejected: " + cmd);

        BLE.notifyStatus();
    }
};

//======================================================
// BLE Startup
//======================================================

void BLEManager::begin()
{
    Log.info("[BLE] Initialising...");

    NimBLEDevice::init(DEVICE_NAME);

    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setMTU(247);

    server = NimBLEDevice::createServer();

    server->setCallbacks(new ServerCallbacks());

    //--------------------------------------------------

    service = server->createService(
        NimBLEUUID(SERVICE_UUID)
    );

    //--------------------------------------------------

    commandChar = service->createCharacteristic(
        NimBLEUUID(COMMAND_UUID),
        NIMBLE_PROPERTY::WRITE |
        NIMBLE_PROPERTY::WRITE_NR
    );

    commandChar->setCallbacks(
        new CommandCallbacks()
    );

    //--------------------------------------------------

    statusChar = service->createCharacteristic(
        NimBLEUUID(STATUS_UUID),
        NIMBLE_PROPERTY::READ |
        NIMBLE_PROPERTY::NOTIFY
    );

    statusChar->setValue(
        "{\"boot\":true}"
    );

    //--------------------------------------------------

    service->start();

    Log.info("[BLE] Service Started");

    //--------------------------------------------------

    NimBLEAdvertising* advertising =
        NimBLEDevice::getAdvertising();

    advertising->addServiceUUID(
        NimBLEUUID(SERVICE_UUID)
    );

    advertising->setName(DEVICE_NAME);

    advertising->enableScanResponse(true);

    advertising->start();

    Log.info("[BLE] Advertising Started");
}

//======================================================

void BLEManager::update()
{
    const unsigned long now = millis();
    if (connected() && now - lastStatus >= 1000)
    {
        lastStatus = now;
        notifyStatus();
    }
}

//======================================================

bool BLEManager::connected() const
{
    return Vehicle.bleConnected();
}

//======================================================

void BLEManager::notifyStatus()
{
    if(statusChar == nullptr)
        return;

    String json = Vehicle.jsonCompact();

    statusChar->setValue(json.c_str());

    statusChar->notify();

    Log.info("[BLE] TX : " + json);

    JsonDocument sensors;
    const DeserializationError error = deserializeJson(sensors, Vehicle.sensorJsonCompact());
    if (error)
    {
        Log.error(String("[BLE] Sensor status serialization failed: ") + error.c_str());
        return;
    }
    const char* const groups[][4] = {
        {"battery", "batteryValid", "temp", "intakeValid"},
        {"water_temp", "waterPumpValid", "waterPumpCalibrated", nullptr},
        {"oilPressure", "oilPressureValid", nullptr, nullptr},
        {"coolantReference", "coolantReferenceValid", nullptr, nullptr}
    };
    for (const auto& group : groups)
    {
        JsonDocument frame;
        for (const char* key : group)
        {
            if (key != nullptr)
                frame[key].set(sensors[key]);
        }
        String sensorJson;
        serializeJson(frame, sensorJson);
        statusChar->setValue(sensorJson.c_str());
        statusChar->notify();
    }
}
