#include "../include/SecurityManager.h"
#include <Preferences.h>
#include "../include/OTAManager.h"
#include <ArduinoJson.h>
#include <esp_system.h>
#include <bootloader_random.h>
#include <mbedtls/md.h>

SecurityManager Security;
namespace {
String randomHex(size_t count) {
    String result;
    const char* digits = "0123456789abcdef";
    for (size_t i = 0; i < count; ++i) {
        uint8_t value = uint8_t(esp_random());
        result += digits[value >> 4]; result += digits[value & 15];
    }
    return result;
}
bool isHex(const String& value, size_t length) {
    if (value.length() != length) return false;
    for (size_t i = 0; i < length; ++i)
        if (!((value[i] >= '0' && value[i] <= '9') || (value[i] >= 'a' && value[i] <= 'f'))) return false;
    return true;
}
}
void SecurityManager::rotateNonce() { challenge = randomHex(16); }
void SecurityManager::begin() {
    Preferences prefs;
    if (!prefs.begin("l200-security", false)) return;
    bootloader_random_enable(); // Seed credentials with hardware entropy before radios start.
    password = prefs.getString("wifi", "");
    keyHex = prefs.getString("key", "");
    pairingPasskey = prefs.getUInt("passkey", 0);
    if (!isHex(keyHex, 64) || password.length() < 16 || pairingPasskey < 100000 || pairingPasskey > 999999) {
        password = randomHex(16);
        keyHex = randomHex(32);
        pairingPasskey = 100000 + esp_random() % 900000;
        configured = prefs.putString("wifi", password) == password.length() &&
                     prefs.putString("key", keyHex) == keyHex.length() &&
                     prefs.putUInt("passkey", pairingPasskey) == sizeof(uint32_t);
    } else configured = true;
    prefs.end();
    rotateNonce();
    bootloader_random_disable();
}
void SecurityManager::update() {
    // Physical USB provisioning only. No credentials in ordinary boot/command logs.
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n') {
            if (serialLine == "SHOW_DEVICE_CREDENTIALS" && configured) {
                Serial.println("WiFi password: " + password);
                Serial.println("Command key (hex): " + keyHex);
                Serial.println("BLE passkey: " + String(pairingPasskey));
            }
            if (serialLine == "ENABLE_OTA_BENCH_LOADS_DISCONNECTED" && configured) {
                OTA.enableBenchWindow();
                Serial.println("OTA bench window requested for 5 minutes. Loads must remain disconnected.");
            }
            serialLine = "";
        } else if (c != '\r') {
            if (serialLine.length() < 40) serialLine += c;
            else serialLine = "";
        }
    }
}
bool SecurityManager::verify(const String& envelope, String& command) {
    if (!configured || envelope.length() > 256) return false;
    JsonDocument doc;
    if (deserializeJson(doc, envelope)) return false;
    if (!doc["command"].is<String>() || !doc["nonce"].is<String>() || !doc["mac"].is<String>()) return false;
    command = doc["command"].as<String>();
    String nonce = doc["nonce"].as<String>();
    String mac = doc["mac"].as<String>();
    if (nonce != challenge || !isHex(mac, 64) || command.length() == 0 || command.length() > 24) return false;
    for (size_t i = 0; i < command.length(); ++i)
        if (!((command[i] >= 'A' && command[i] <= 'Z') || command[i] == '_')) return false;
    if (!validMac("L200-CMD-V2\n" + nonce + "\n" + command, mac)) return false;
    rotateNonce(); // Consume before dispatch, including rejected commands; shared across BLE and HTTP.
    return true;
}

bool SecurityManager::validMac(const String& payload, const String& mac) const {
    if (!configured || !isHex(mac, 64)) return false;
    uint8_t key[32], expected[32];
    for (size_t i = 0; i < 32; ++i) key[i] = strtoul(keyHex.substring(2*i, 2*i+2).c_str(), nullptr, 16);
    if (mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), key, sizeof(key),
        reinterpret_cast<const uint8_t*>(payload.c_str()), payload.length(), expected) != 0) return false;
    uint8_t difference = 0;
    for (size_t i = 0; i < 32; ++i)
        difference |= expected[i] ^ uint8_t(strtoul(mac.substring(2*i, 2*i+2).c_str(), nullptr, 16));
    return difference == 0;
}
bool SecurityManager::verifyOta(const String& envelope, size_t& size, String& digest) {
    if (!configured || envelope.length() > 512) return false;
    JsonDocument doc;
    if (deserializeJson(doc, envelope)) return false;
    if (!doc["nonce"].is<String>() || !doc["sha256"].is<String>() ||
        !doc["target"].is<String>() || !doc["mac"].is<String>() || !doc["size"].is<uint32_t>()) return false;
    String nonce = doc["nonce"].as<String>();
    digest = doc["sha256"].as<String>();
    size = doc["size"].as<uint32_t>();
    if (nonce != challenge || doc["target"].as<String>() != "nodemcu32s" ||
        !isHex(digest, 64) || size < 24 || size > OTA.capacity()) return false;
    String payload = "L200-OTA-V1\n" + nonce + "\nnodemcu32s\n" + String(size) + "\n" + digest;
    if (!validMac(payload, doc["mac"].as<String>())) return false;
    rotateNonce();
    return true;
}
