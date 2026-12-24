#pragma once
#include <cmath>
struct TiltReference {
    float x = 0, y = 0, z = 1;
    bool valid() const {
        const float n = x*x+y*y+z*z;
        return std::isfinite(n) && n >= 0.64f && n <= 1.44f;
    }
    void rotate(float& x0, float& y0, float& z0) const {
        const float n = std::sqrt(x*x+y*y+z*z);
        const float ux=x/n, uy=y/n, uz=z/n;
        if (uz < -0.99999f) { y0=-y0; z0=-z0; return; }
        const float qn=std::sqrt(2.0f*(1.0f+uz));
        const float qw=(1.0f+uz)/qn, qx=uy/qn, qy=-ux/qn;
        const float tx=2*qy*z0, ty=-2*qx*z0, tz=2*(qx*y0-qy*x0);
        x0 += qw*tx + qy*tz;
        y0 += qw*ty - qx*tz;
        z0 += qw*tz + qx*ty - qy*tx;
    }
};
struct TiltSamples {
    unsigned count=0;
    float sum[3]={}, low[3]={}, high[3]={};
    bool add(float x,float y,float z) {
        TiltReference sample; sample.x=x; sample.y=y; sample.z=z;
        if(!sample.valid()) return false;
        const float v[3]={x,y,z};
        for(int i=0;i<3;i++) {
            if(!count) low[i]=high[i]=v[i];
            if(v[i]<low[i]) low[i]=v[i];
            if(v[i]>high[i]) high[i]=v[i];
            sum[i]+=v[i];
        }
        ++count;
        return true;
    }
    bool stable() const {
        if(count<32) return false;
        for(int i=0;i<3;i++) if(high[i]-low[i]>0.08f) return false;
        return true;
    }
    TiltReference average() const {
        TiltReference r;
        if(count) { r.x=sum[0]/count; r.y=sum[1]/count; r.z=sum[2]/count; }
        return r;
    }
};
