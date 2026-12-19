#include <cassert>
#include <cmath>
#include "../../include/CabinProbe.h"
FakeProbeBus probeBus;
uint32_t clockMs=0;
uint32_t millis() { return clockMs; }
void cycle(CabinProbe& p) { p.update(true);clockMs+=800;p.update(true); }
int main() {
    CabinProbe p;p.begin(23);
    assert(!p.valid());
    p.update(true);clockMs=799;p.update(true);assert(!p.valid());
    clockMs=800;p.update(true);assert(p.valid() && p.celsius()==23.5f);
    // Timed outputs/OTA suppress every bus operation, even when overdue.
    unsigned calls=probeBus.calls;clockMs+=4000;p.update(false);
    assert(probeBus.calls==calls && !p.valid());
    cycle(p);assert(p.valid());
    probeBus.present=false;p.update(true);assert(!p.valid());
    clockMs+=2000;p.update(true);assert(!p.valid());
    probeBus.present=true;clockMs+=2000;cycle(p);assert(p.valid());
    probeBus.badCrc=true;cycle(p);assert(!p.valid());
    probeBus.badCrc=false;clockMs+=2000;cycle(p);assert(p.valid());
    probeBus.raw=0x0550;cycle(p);assert(!p.valid());
    probeBus.raw=-160;clockMs+=2000;cycle(p);assert(p.valid() && p.celsius()==-10);
    probeBus.raw=126*16;cycle(p);assert(!p.valid());
    probeBus.raw=0;clockMs+=2000;cycle(p);assert(p.valid() && p.celsius()==0);
    probeBus.complete=false;cycle(p);assert(!p.valid());
    probeBus.complete=true;probeBus.externalPower=false;clockMs+=2000;p.update(true);assert(!p.valid());
    probeBus.externalPower=true;clockMs=UINT32_MAX-400;p.begin(23);
    p.update(true);clockMs=399;p.update(true);assert(p.valid());
}
