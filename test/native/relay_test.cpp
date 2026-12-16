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
void pinMode(uint8_t p,int m) { actions.push_back({p,m,true}); assert(levels[p] == HIGH); }
void digitalWrite(uint8_t p,int v) { actions.push_back({p,v,false}); levels[p]=v; }
int main() {
    Relays.begin();
    assert(actions.size()==10);
    for (int i=0;i<10;i+=2) { assert(!actions[i].mode); assert(actions[i+1].mode); }
    Relays.lock(); Relays.unlock();
    assert(Relays.lockPulseActive()); assert(!Relays.unlockPulseActive());
    now=LOCK_PULSE_TIME; Relays.update();
    assert(!Relays.lockPulseActive()); assert(levels[PIN_LOCK_RELAY]==HIGH);
    Relays.unlock(); Relays.lock();
    assert(Relays.unlockPulseActive()); assert(!Relays.lockPulseActive());
    Relays.ignitionOn(); Relays.starter();
    Relays.ignitionOff();
    assert(!Relays.starterActive()); assert(levels[PIN_STARTER_RELAY]==HIGH);
    Relays.starter(); now+=STARTER_TIME-1; Relays.update(); assert(Relays.starterActive());
    now++; Relays.update(); assert(!Relays.starterActive());
    now=UINT32_MAX-100; Relays.starter(); now=STARTER_TIME-101; Relays.update();
    assert(!Relays.starterActive()); // millis rollover
}
