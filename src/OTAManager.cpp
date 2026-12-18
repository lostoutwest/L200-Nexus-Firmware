#include "../include/OTAManager.h"
#include "../include/Config.h"
#include "../include/VehicleController.h"
#include "../include/RelayManager.h"
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <esp_app_format.h>
#include <algorithm>
#include <cstring>

OTAManager OTA;
namespace {
constexpr uint32_t BENCH_WINDOW_MS = 300000;
constexpr uint32_t SESSION_MS = 120000;
String randomTicket() {
    String result;
    const char* digits = "0123456789abcdef";
    for (int i = 0; i < 16; ++i) {
        uint8_t v = uint8_t(esp_random());
        result += digits[v >> 4]; result += digits[v & 15];
    }
    return result;
}
}
void OTAManager::begin() { mbedtls_sha256_init(&hash); }
size_t OTAManager::capacity() const {
    const esp_partition_t* slot = esp_ota_get_next_update_partition(nullptr);
    return slot ? slot->size : 0;
}
bool OTAManager::safeToUpdate() const {
    const auto& state = Vehicle.state();
    if (state.ignition || state.engineRunning || Relays.starterActive() ||
        Relays.lockPulseActive() || Relays.unlockPulseActive()) return false;
#if ENGINE_SIGNAL_VERIFIED
    return digitalRead(PIN_ENGINE_RUNNING) != ENGINE_RUNNING_ACTIVE;
#else
    // Physical operator declaration; this is not automatic load detection.
    return benchEnabled && uint32_t(millis() - benchAt) < BENCH_WINDOW_MS;
#endif
}
bool OTAManager::busy() const {
    return phase == Phase::Authorized || phase == Phase::Receiving ||
           phase == Phase::Verified || phase == Phase::Rebooting;
}
bool OTAManager::ready() const { return !busy() && capacity() > 0 && safeToUpdate(); }
void OTAManager::quietOutputs() {
    Vehicle.disarmAlarm();
    Vehicle.stopEngine();
    Vehicle.headlights(false);
    Relays.safeOff();
}
void OTAManager::enableBenchWindow() {
    if (busy()) return;
    quietOutputs();
    benchEnabled = true;
    benchAt = millis();
}
bool OTAManager::authorize(size_t size, const String& digest) {
    if (!ready() || size < 24 || size > capacity() || digest.length() != 64) return false;
    for (size_t i = 0; i < digest.length(); ++i)
        if (!((digest[i] >= '0' && digest[i] <= '9') || (digest[i] >= 'a' && digest[i] <= 'f'))) return false;
    quietOutputs();
    expectedSize = size;
    expectedHash = digest;
    receivedSize = 0;
    headerSize = 0;
    failure = "";
    uploadTicket = randomTicket();
    sessionAt = millis();
    phase = Phase::Authorized;
    return true;
}
void OTAManager::fail(const char* message) {
    if (phase == Phase::Rebooting) return;
    Update.abort();
    uploadTicket = "";
    failure = message;
    phase = Phase::Failed;
}
void OTAManager::startUpload(const String& ticketValue) {
    if (phase != Phase::Authorized || uploadTicket.isEmpty() || ticketValue != uploadTicket ||
        uint32_t(millis() - sessionAt) >= SESSION_MS || !safeToUpdate()) {
        fail("Upload authorization expired or update interlock refused"); return;
    }
    uploadTicket = ""; // One upload only, even if it fails.
    if (!Update.begin(expectedSize, U_FLASH) || mbedtls_sha256_starts_ret(&hash, 0) != 0) {
        fail("Cannot start inactive firmware slot"); return;
    }
    phase = Phase::Receiving;
}
void OTAManager::write(const uint8_t* data, size_t length) {
    if (phase != Phase::Receiving) return;
    if (!safeToUpdate() || uint32_t(millis() - sessionAt) >= SESSION_MS ||
        length > expectedSize - receivedSize) { fail("Upload timed out, oversized or unsafe"); return; }
    static_assert(sizeof(esp_image_header_t) == sizeof(imageHeader), "Check ESP32 image header layout");
    if (headerSize < sizeof(imageHeader)) {
        const size_t count = std::min(length, sizeof(imageHeader) - headerSize);
        memcpy(imageHeader + headerSize, data, count);
        headerSize += count;
        if (headerSize == sizeof(imageHeader)) {
            esp_image_header_t header;
            memcpy(&header, imageHeader, sizeof(header));
            if (header.chip_id != ESP_CHIP_ID_ESP32) { fail("Wrong chip target; L200 requires classic ESP32"); return; }
        }
    }
    if ((receivedSize == 0 && length > 0 && data[0] != 0xE9) ||
        mbedtls_sha256_update_ret(&hash, data, length) != 0 ||
        Update.write(const_cast<uint8_t*>(data), length) != length) {
        fail("Invalid firmware image or flash write failure"); return;
    }
    receivedSize += length;
}
void OTAManager::finishUpload() {
    if (phase != Phase::Receiving) return;
    if (receivedSize != expectedSize) { fail("Incomplete firmware image"); return; }
    uint8_t digest[32];
    if (mbedtls_sha256_finish_ret(&hash, digest) != 0) { fail("Cannot verify firmware digest"); return; }
    const char* digits = "0123456789abcdef";
    String actual;
    for (uint8_t v : digest) { actual += digits[v >> 4]; actual += digits[v & 15]; }
    if (actual != expectedHash) { fail("Firmware SHA-256 mismatch"); return; }
    phase = Phase::Verified; // Do not select boot slot until the complete HTTP request ends.
}
void OTAManager::abortUpload() { fail("Upload interrupted"); }
bool OTAManager::commit() {
    if (phase != Phase::Verified || !safeToUpdate() ||
        uint32_t(millis() - sessionAt) >= SESSION_MS) {
        fail("Firmware was not verified or update interlock refused"); return false;
    }
    if (!Update.end(false)) { fail("Firmware validation or activation failed"); return false; }
    quietOutputs();
    benchEnabled = false;
    phase = Phase::Rebooting;
    rebootAt = millis();
    return true;
}
void OTAManager::update() {
    if (phase == Phase::Rebooting) {
        if (uint32_t(millis() - rebootAt) >= 1500) ESP.restart();
        return;
    }
    if (busy() && (uint32_t(millis() - sessionAt) >= SESSION_MS || !safeToUpdate()))
        fail("Update authorization expired or vehicle became unsafe");
}
