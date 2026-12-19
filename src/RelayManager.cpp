#include "../include/RelayManager.h"
#include "../include/Config.h"

RelayManager Relays;
namespace {
int activeLevel(uint8_t pin) {
    if (pin == PIN_LOCK_RELAY) return LOCK_RELAY_ACTIVE_LEVEL;
    if (pin == PIN_UNLOCK_RELAY) return UNLOCK_RELAY_ACTIVE_LEVEL;
    return LOW;
}
int inactiveLevel(uint8_t pin) { return activeLevel(pin) == HIGH ? LOW : HIGH; }
}



//====================================================
// Initialisation
//====================================================

void RelayManager::begin()
{
#if PIN_HORN_RELAY >= 0
    digitalWrite(PIN_HORN_RELAY, HIGH);
    pinMode(PIN_HORN_RELAY, OUTPUT);
#endif
    for (uint8_t pin : {PIN_LOCK_RELAY, PIN_UNLOCK_RELAY, PIN_IGNITION_RELAY,
                        PIN_STARTER_RELAY, PIN_HEADLIGHT_RELAY}) {
        digitalWrite(pin, inactiveLevel(pin));
        pinMode(pin, OUTPUT);
    }
}

//====================================================
// Main Update
//====================================================

void RelayManager::update()
{
    updatePulse(lockTimer);
    updatePulse(unlockTimer);
    updatePulse(starterTimer);
    updatePulse(hornTimer);
}

//====================================================
// Pulse Engine
//====================================================

void RelayManager::startPulse(
    Pulse& timer,
    uint8_t pin,
    uint16_t duration)
{
    digitalWrite(pin, activeLevel(pin));

    timer.active = true;
    timer.pin = pin;
    timer.duration = duration;
    timer.startTime = millis();
}

void RelayManager::updatePulse(Pulse& timer)
{
    if (!timer.active)
        return;

    if ((millis() - timer.startTime) >= timer.duration)
    {
        digitalWrite(timer.pin, inactiveLevel(timer.pin));

        timer.active = false;
    }
}

//====================================================
// Lock
//====================================================

void RelayManager::lock()
{
    // Use non-blocking pulse for lock
    if (lockTimer.active || unlockTimer.active)
        return;

    startPulse(
        lockTimer,
        PIN_LOCK_RELAY,
        LOCK_PULSE_TIME
    );
}

//====================================================
// Unlock
//====================================================

void RelayManager::unlock()
{
    if (lockTimer.active || unlockTimer.active)
        return;

    startPulse(
        unlockTimer,
        PIN_UNLOCK_RELAY,
        UNLOCK_PULSE_TIME
    );
}

//====================================================
// Ignition
//====================================================

void RelayManager::ignitionOn()
{
    digitalWrite(
        PIN_IGNITION_RELAY,
        LOW
    );
}

void RelayManager::ignitionOff()
{
    cancelStarter();
    digitalWrite(
        PIN_IGNITION_RELAY,
        HIGH
    );
}

//====================================================
// Starter
//====================================================

void RelayManager::starter()
{
    if (starterTimer.active)
        return;

    startPulse(
        starterTimer,
        PIN_STARTER_RELAY,
        STARTER_TIME
    );
}

//====================================================
// Headlights
//====================================================

void RelayManager::headlights(bool state)
{
    digitalWrite(
        PIN_HEADLIGHT_RELAY,
        !state
    );
}

//====================================================
// Status
//====================================================

bool RelayManager::lockPulseActive() const
{
    return lockTimer.active;
}

bool RelayManager::unlockPulseActive() const
{
    return unlockTimer.active;
}

bool RelayManager::starterActive() const
{
    return starterTimer.active;
}

void RelayManager::cancelStarter() {
    digitalWrite(PIN_STARTER_RELAY, HIGH);
    starterTimer.active = false;
}

bool RelayManager::hornPulse() {
#if PIN_HORN_RELAY >= 0
    if (hornTimer.active) return false; // Repeats cannot extend the pulse.
    startPulse(hornTimer, PIN_HORN_RELAY, HORN_PULSE_MS);
    return true;
#else
    return false;
#endif
}
void RelayManager::cancelHorn() {
#if PIN_HORN_RELAY >= 0
    digitalWrite(PIN_HORN_RELAY, HIGH);
#endif
    hornTimer.active = false;
}
bool RelayManager::hornActive() const { return hornTimer.active; }

void RelayManager::safeOff() {
    lockTimer.active = unlockTimer.active = starterTimer.active = false;
    for (uint8_t pin : {PIN_LOCK_RELAY, PIN_UNLOCK_RELAY, PIN_IGNITION_RELAY,
                        PIN_STARTER_RELAY, PIN_HEADLIGHT_RELAY}) digitalWrite(pin, inactiveLevel(pin));
    cancelHorn();
}
