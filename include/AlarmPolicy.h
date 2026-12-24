#pragma once
#include <stdint.h>
#include <math.h>

// One finite alarm cycle per arming; unsigned time arithmetic handles rollover.
class AlarmPolicy {
public:
    bool armed = false;
    bool active = false;
    bool triggered = false;
    bool arm(uint32_t now, float pitch, float roll, bool ready) {
        if (!ready) return false;
        if (armed) return true;
        armed = true;
        active = triggered = false;
        armedAt = now;
        baselinePitch = pitch;
        baselineRoll = roll;
        return true;
    }
    void disarm() { armed = active = triggered = false; }
    // Returns true only when a new bounded horn pulse is due.
    bool update(uint32_t now, bool fresh, bool impact, float pitch, float roll) {
        if (!armed) return false;
        if (now - armedAt < 15000) return false;
        if (!triggered && fresh && (impact || fabsf(pitch - baselinePitch) >= 8.0f ||
            fabsf(roll - baselineRoll) >= 8.0f)) {
            triggered = active = true;
            startedAt = now;
            lastPulse = now - 1000;
        }
        if (!active) return false;
        if (now - startedAt >= 30000) { active = false; return false; }
        if (now - lastPulse < 1000) return false;
        lastPulse = now;
        return true;
    }
private:
    uint32_t armedAt = 0, startedAt = 0, lastPulse = 0;
    float baselinePitch = 0, baselineRoll = 0;
};
