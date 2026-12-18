#include "../../include/AlarmPolicy.h"
#include <cassert>
int main() {
    AlarmPolicy a;
    assert(!a.arm(0,0,0,false)); // no verified output/sensor
    assert(!a.armed);
    assert(a.arm(0,20,10,true)); // parked slope becomes baseline
    assert(!a.update(14999,true,true,40,30)); // settling
    assert(!a.update(15000,true,false,20,10)); // slope is not tow
    assert(!a.update(15001,false,true,40,30)); // stale sensor
    assert(a.update(15002,true,false,29,10)); // tow relative to arm
    assert(a.active);
    assert(!a.update(15352,true,true,29,10));
    assert(a.update(16002,true,true,29,10));
    assert(!a.update(45002,true,true,29,10)); // bounded even with persistent trigger
    assert(!a.active && a.triggered && a.armed);
    assert(!a.update(90000,true,true,50,50)); // no automatic retrigger
    a.disarm(); assert(!a.active && !a.armed);
    assert(a.arm(UINT32_MAX-100,0,0,true));
    assert(a.update(14900,true,true,0,0)); // rollover settling elapsed
    a.disarm(); assert(!a.update(15900,true,true,0,0));
}
