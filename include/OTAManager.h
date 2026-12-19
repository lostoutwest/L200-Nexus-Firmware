#pragma once
#include <Arduino.h>
#include <mbedtls/sha256.h>

class OTAManager {
public:
    void begin();
    void update();
    void enableBenchWindow();
    bool ready() const;
    bool busy() const;
    size_t capacity() const;
    bool authorize(size_t size, const String& sha256);
    const String& ticket() const { return uploadTicket; }
    void startUpload(const String& ticket);
    void write(const uint8_t* data, size_t length);
    void finishUpload();
    void abortUpload();
    bool commit();
    const String& error() const { return failure; }
private:
    enum class Phase { Idle, Authorized, Receiving, Verified, Failed, Rebooting };
    Phase phase = Phase::Idle;
    bool benchEnabled = false;
    uint32_t benchAt = 0, sessionAt = 0, rebootAt = 0;
    size_t expectedSize = 0, receivedSize = 0;
    uint8_t imageHeader[24] = {};
    size_t headerSize = 0;
    String expectedHash, uploadTicket, failure;
    mbedtls_sha256_context hash;
    void fail(const char* message);
    bool safeToUpdate() const;
    void quietOutputs();
};
extern OTAManager OTA;
