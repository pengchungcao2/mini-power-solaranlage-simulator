#pragma once

// A paused window or a single long frame should never resize the world.
// Repeated expensive frames, however, must still contribute to the budget.
namespace solarsettings {
struct Cadence {
    int samples=0, fast=0, stalls=0;
    double sum=0., mean=0.;
    int next(int scale,double ms,double cap,bool shared=false) {
        if(!(ms>0.) || ms>2000.) { *this={}; return scale; }
        if(ms>400.) {
            if(++stalls<6) { fast=0; return scale; }
            ms=400.;
        } else stalls=0;
        sum+=ms;
        if(++samples<5 || sum<750.)return scale;
        mean=sum/samples;
        samples=0; sum=0.;
        // Allow a limited 45 FPS session to climb back from a busy scene.
        const double threshold=cap>=40. && cap<=50.?1050./cap:(shared?20.:21.);
        fast=mean<threshold?fast+1:0;
        if(mean>(shared?29.:35.) && scale>50)return scale>62?scale-12:50;
        if(fast>=(shared?5:3) && scale<120){fast=0; return scale<114?scale+6:120;}
        return scale;
    }
};
}
