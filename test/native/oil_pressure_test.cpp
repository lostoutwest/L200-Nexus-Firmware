#include <cassert>
#include <cmath>
#include <Wire.h>
#include "../../include/OilPressure.h"
FakeWire Wire;
uint32_t clockMs = 0;
uint32_t millis() { return clockMs; }
void cycle(OilPressureSensor& p, uint16_t raw) {
    Wire.raw = raw;
    clockMs += 100;
    p.update(true);
    clockMs += 12;
    p.update(true);
}
int main() {
    OilPressureSensor p; p.begin(); assert(!p.valid());
    p.update(true); assert(Wire.config == 0xE383);
    clockMs = 11; p.update(true); assert(!p.valid());
    clockMs = 12; p.update(true); assert(p.valid() && p.psi() == 0);
    cycle(p,12000); assert(p.valid() && fabsf(p.psi() - 75) < 0.01f);
    cycle(p,21600); assert(p.valid() && fabsf(p.psi() - 150) < 0.01f);
    cycle(p,0); assert(!p.valid()); // disconnected or grounded signal
    cycle(p,24000); assert(!p.valid()); // short to 5V
    cycle(p,12000); assert(p.valid());
    unsigned calls = Wire.calls; clockMs+=1500; p.update(false); assert(!p.valid() && Wire.calls == calls);
    cycle(p,12000); assert(p.valid());
    Wire.present=false; cycle(p,12000); assert(!p.valid());
    Wire.present=true; cycle(p,12000); assert(p.valid());
    Wire.shortRead=true; cycle(p,12000); assert(!p.valid());
    Wire.shortRead=false; Wire.wrongConfig=true; cycle(p,12000); assert(!p.valid());
    Wire.wrongConfig=false; Wire.ready=false; cycle(p,12000); assert(!p.valid());
    clockMs+=60; p.update(true); assert(!p.valid());
    Wire.ready=true; cycle(p,12000); assert(p.valid());
    clockMs=UINT32_MAX-5; p.begin(); p.update(true); clockMs=6; p.update(true); assert(p.valid());
    float v=0; assert(!OilPressureSensor::decode(-1,v)); assert(OilPressureSensor::decode(2400,v) && fabsf(v)<0.01f);
}
