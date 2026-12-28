#pragma once

// A paused window or a single long frame should never resize the world.
// Repeated expensive frames, however, must still contribute to the budget.
namespace solarsettings {
struct Cadence {
    int samples=0, fast=0, stalls=0, slow=0;
    double sum=0., mean=0.;
    static constexpr int initialScale(bool shared) { return shared?68:80; }
    int next(int scale,double ms,double cap,bool shared=false,bool quick=true) {
        if(!(ms>0.) || ms>2000.) { *this={}; return scale; }
        // A sustained drop below 30 FPS just after a scene change may be
        // hidden by the cheap frames still in the previous 750 ms sample.
        // Waiting for the user's frame limiter is not a GPU overrun. Allow
        // five percent scheduling jitter, including fixed 24 and 30 FPS.
        const double limited=cap>0.?1050./cap:0.;
        if(shared && quick && scale>50 && (cap<=0. || cap>30.) && ms>1000./30. && ms>limited && ms<=400.) ++slow;
        else slow=0;
        if(ms>400.) {
            if(++stalls<6) { fast=0; return scale; }
            ms=400.;
        } else stalls=0;
        sum+=ms;
        ++samples;
        const bool overloaded=slow>=7;
        const bool window=samples>=5 && sum>=750.;
        if(!overloaded && !window)return scale;
        mean=sum/samples;
        // Keep the normal recovery sample period independent of an early
        // signal. Sample() resets it when a scale change actually applies.
        if(window) { samples=0; sum=0.; }
        // A capped session must also recover after a busy scene. At low
        // caps on-time frames only justify returning to the starting scale.
        const double threshold=cap>0. && cap<=50.?limited:(shared?20.:21.);
        const int ceiling=cap>0. && cap<40.?initialScale(shared):120;
        fast=mean<threshold?fast+1:0;
        if((overloaded || (mean>(shared?29.:35.) && mean>limited)) && scale>50) {
            slow=fast=0;
            return scale>62?scale-12:50;
        }
        if(fast>=(shared?5:3) && scale<ceiling){fast=0; return scale+6<ceiling?scale+6:ceiling;}
        return scale;
    }
};
}
