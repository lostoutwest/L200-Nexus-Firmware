#include "Arduino.h"
#include "../../include/RelayManager.h"
#include "../../include/Config.h"
#include <cassert>
#include <map>
#include <vector>
struct Action { uint8_t pin; int value; bool mode; };
std::vector<Action> actions;
std::map<uint8_t,int> levels;
uint32_t now = 0;
uint32_t millis() { return now; }
void pinMode(uint8_t p,int m) { actions.push_back({p,m,true}); assert(levels[p] == ((p==PIN_LOCK_RELAY || p==PIN_UNLOCK_RELAY) ? LOW : HIGH)); }
void digitalWrite(uint8_t p,int v) { actions.push_back({p,v,false}); levels[p]=v; }
int main() {
    Relays.begin();
#if PIN_HORN_RELAY >= 0
    assert(actions.size()==12);
#else
    assert(actions.size()==10);
#endif
    for (int i=0;i<10;i+=2) { assert(!actions[i].mode); assert(actions[i+1].mode); }
#if PIN_HORN_RELAY >= 0
    assert(levels[PIN_HORN_RELAY] == HIGH);
    assert(Relays.hornPulse());
    now = HORN_PULSE_MS - 1;
    assert(!Relays.hornPulse()); // repeated taps cannot prolong a beep
    Relays.update(); assert(Relays.hornActive());
    now++; Relays.update(); assert(!Relays.hornActive());
    assert(levels[PIN_HORN_RELAY] == HIGH);
    assert(Relays.hornPulse()); Relays.cancelHorn();
    assert(!Relays.hornActive() && levels[PIN_HORN_RELAY] == HIGH);
    now = 0;
#else
    assert(!Relays.hornPulse());
#endif
    Relays.lock(); Relays.unlock();
    assert(levels[PIN_LOCK_RELAY]==HIGH && levels[PIN_UNLOCK_RELAY]==LOW);
    assert(Relays.lockPulseActive()); assert(!Relays.unlockPulseActive());
    now=LOCK_PULSE_TIME; Relays.update();
    assert(!Relays.lockPulseActive()); assert(levels[PIN_LOCK_RELAY]==LOW);
    Relays.unlock(); Relays.lock();
    assert(levels[PIN_UNLOCK_RELAY]==HIGH && levels[PIN_LOCK_RELAY]==LOW);
    assert(Relays.unlockPulseActive()); assert(!Relays.lockPulseActive());
    Relays.ignitionOn(); Relays.starter();
    Relays.ignitionOff();
    assert(!Relays.starterActive()); assert(levels[PIN_STARTER_RELAY]==HIGH);
    Relays.starter(); now+=STARTER_TIME-1; Relays.update(); assert(Relays.starterActive());
    now++; Relays.update(); assert(!Relays.starterActive());
    Relays.lock(); Relays.starter(); Relays.headlights(true);
    Relays.safeOff();
    assert(!Relays.lockPulseActive() && !Relays.unlockPulseActive() && !Relays.starterActive());
    for (uint8_t pin : {PIN_LOCK_RELAY, PIN_UNLOCK_RELAY, PIN_IGNITION_RELAY,
                        PIN_STARTER_RELAY, PIN_HEADLIGHT_RELAY}) assert(levels[pin] == ((pin==PIN_LOCK_RELAY || pin==PIN_UNLOCK_RELAY) ? LOW : HIGH));
    now=UINT32_MAX-100; Relays.starter(); now=STARTER_TIME-101; Relays.update();
    assert(!Relays.starterActive()); // millis rollover
}
