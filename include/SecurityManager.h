#pragma once
#include <Arduino.h>

// All methods except enqueueing BLE packets run exclusively in the main loop.
class SecurityManager {
public:
    void begin();
    void update();
    bool ready() const { return configured; }
    const String& wifiPassword() const { return password; }
    uint32_t passkey() const { return pairingPasskey; }
    const String& nonce() const { return challenge; }
    bool verify(const String& envelope, String& command);
    bool verifyOta(const String& envelope, size_t& size, String& digest);
    bool validMac(const String& payload, const String& mac) const;
private:
    bool configured = false;
    String password, keyHex, challenge, serialLine;
    uint32_t pairingPasskey = 0;
    void rotateNonce();
};
extern SecurityManager Security;
