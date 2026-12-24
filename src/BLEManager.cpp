#include "../include/BLEManager.h"
#include "../include/VehicleController.h"
#include "../include/Config.h"
#include "../include/SecurityManager.h"
#include "../include/CommandDispatcher.h"
#include <ArduinoJson.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

BLEManager BLE;
namespace {
struct Packet { char body[257]; uint16_t connection; };
QueueHandle_t commands = nullptr;
uint32_t lastNotify = 0;
String bleStatusJson() {
    JsonDocument state;
    deserializeJson(state, Vehicle.json());
    JsonDocument doc;
    // OTA metadata remains on HTTP /api/status. Keep this value under the
    // Bluetooth 512-byte characteristic limit; command ACKs are separate.
    for (const char* key : {"locked", "ignition", "engine", "headlights",
            "battery_valid", "coolant_valid", "engine_valid", "cranking",
            "remote_start_enabled", "firmwareVersion", "mma8452qAvailable",
            "protocol", "nonce", "horn_available",
            "alarm_available", "alarm_armed", "alarm_active",
            "cabinTemperatureValid", "oilPressureValid"})
        doc[key] = state[key];
    // One decimal keeps the full status below 512 bytes even at
    // extreme readings. HTTP retains the original precision.
    for (const char* key : {"pitch", "roll", "cabinTemperature", "oilPressure"}) {
        if (state[key].isNull()) doc[key] = nullptr;
        else doc[key] = round(double(state[key].as<float>()) * 10.0) / 10.0;
    }
    String out;
    serializeJson(doc, out);
    return out;
}

class ServerCallbacks : public NimBLEServerCallbacks {
    void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
        NimBLEDevice::getAdvertising()->start();
    }
    void onAuthenticationComplete(NimBLEConnInfo& info) override {
        if (!info.isEncrypted() || !info.isAuthenticated() || !info.isBonded())
            NimBLEDevice::getServer()->disconnect(info.getConnHandle());
    }
};
class CommandCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& info) override {
        if (!info.isEncrypted() || !info.isAuthenticated() || !info.isBonded()) return;
        const std::string value = characteristic->getValue();
        if (value.empty() || value.size() > 256 || !commands) return;
        Packet packet{};
        memcpy(packet.body, value.data(), value.size());
        packet.connection = info.getConnHandle();
        // Never touch Vehicle, Security or relay state from the NimBLE task.
        xQueueSend(commands, &packet, 0); // A full queue produces no acknowledgement; client times out.
    }
};
}
void BLEManager::begin() {
    if (!Security.ready()) return;
    commands = xQueueCreate(8, sizeof(Packet));
    if (!commands) return;
    NimBLEDevice::init(DEVICE_NAME);
    NimBLEDevice::setMTU(517);
    NimBLEDevice::setSecurityAuth(true, true, true); // bonding, MITM, secure connections
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
    NimBLEDevice::setSecurityPasskey(Security.passkey());
    server = NimBLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());
    service = server->createService(NimBLEUUID(SERVICE_UUID));
    commandChar = service->createCharacteristic(NimBLEUUID(COMMAND_UUID),
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN);
    commandChar->setCallbacks(new CommandCallbacks());
    statusChar = service->createCharacteristic(NimBLEUUID(STATUS_UUID),
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::READ_AUTHEN | NIMBLE_PROPERTY::NOTIFY);
    statusChar->setValue(bleStatusJson().c_str());
    if (!server->start()) return;
    auto* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID(NimBLEUUID(SERVICE_UUID));
    advertising->setName(DEVICE_NAME);
    advertising->enableScanResponse(true);
    advertising->start();
}
void BLEManager::update() {
    if (!server) return;
    Vehicle.setBLEConnected(server->getConnectedCount() > 0);
    Packet packet;
    // Bound work per loop so hostile traffic cannot starve relay timeouts.
    if (xQueueReceive(commands, &packet, 0) == pdTRUE) {
        auto peer = server->getPeerInfoByHandle(packet.connection);
        String command;
        bool authenticated = peer.isEncrypted() && peer.isAuthenticated() && peer.isBonded() &&
                             Security.verify(String(packet.body), command);
        bool accepted = authenticated && dispatchCommand(command);
        JsonDocument doc;
        JsonDocument state;
        deserializeJson(state, Vehicle.json());
        for (const char* key : {"nonce", "cranking", "ignition", "engine", "tiltCalibrationStatus"})
            doc[key] = state[key];
        doc["ok"] = accepted;
        doc["command"] = command;
        JsonDocument request;
        if (!deserializeJson(request, packet.body)) doc["request_nonce"] = request["nonce"].as<String>();
        String result; serializeJson(doc, result);
        statusChar->setValue(result.c_str());
        statusChar->notify(packet.connection);
    }
    if (millis() - lastNotify >= BLE_NOTIFY_MS) {
        lastNotify = millis();
        notifyStatus();
    }
}
bool BLEManager::connected() const { return Vehicle.bleConnected(); }
void BLEManager::notifyStatus() {
    if (!statusChar) return;
    statusChar->setValue(bleStatusJson().c_str());
    statusChar->notify();
}
