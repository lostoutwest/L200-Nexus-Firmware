#include "../../include/TiltCalibration.h"
#include <cassert>
#include <limits>
void check(float x,float y,float z) {
    TiltReference r; r.x=x; r.y=y; r.z=z;
    assert(r.valid());
    const float norm=std::sqrt(x*x+y*y+z*z);
    r.rotate(x,y,z);
    assert(std::fabs(x)<0.0001f && std::fabs(y)<0.0001f);
    assert(std::fabs(z-norm)<0.0001f);
}
int main() {
    check(0,0,1); check(0,1,0); check(1,0,0); check(0,0,-1);
    check(0.1f,0.99f,0.02f); check(0.2f,0.3f,0.93f);
    TiltReference r; float x=.5f,y=0,z=.8660254f;
    r.rotate(x,y,z); assert(std::fabs(std::atan2(x,z)*57.2957795f-30)<.001f);
    TiltSamples s; assert(!s.stable());
    for(int i=0;i<32;i++) assert(s.add(0,1,0));
    assert(s.stable()); assert(s.average().valid());
    assert(!s.add(0,0,0)); assert(!s.add(0,0,2));
    assert(!s.add(std::numeric_limits<float>::quiet_NaN(),0,1));
    TiltSamples moving; for(int i=0;i<32;i++) moving.add(i%2?.15f:0,0,1);
    assert(!moving.stable());
    // Arbitrary installed orientation: rotation preserves magnitude for tilted inputs.
    TiltReference a; a.x=0; a.y=1; a.z=0;
    x=.3f;y=.9f;z=.1f; float n=x*x+y*y+z*z;
    a.rotate(x,y,z); assert(std::fabs(x*x+y*y+z*z-n)<.00001f);
}
