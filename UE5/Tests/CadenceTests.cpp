#include "../Source/Solarwerk/SolarCadence.h"
#include <cassert>
#include <initializer_list>
int main() {
    // At a 45 fps cap a healthy frame cannot be faster than 22.22 ms.
    for(double cap : {0.,45.}){
        solarsettings::Cadence c;
        int scale=68;
        for(int i=0;i<90;++i)scale=c.next(scale,42.,cap,true);
        assert(scale==50);
        for(int i=0;i<220;++i)scale=c.next(scale,cap?1000./cap:18.,cap,true);
        assert(scale>50);
    }
    for(double dt : {95.,450.}){
        solarsettings::Cadence c;
        int scale=80;
        auto frames=[&](int count,double ms){while(count-->0)scale=c.next(scale,ms,45.);};
        frames(4,500.);
        assert(scale==80);
        for(int i=0;i<32;++i){frames(4,dt);frames(1,430.);}
        assert(scale==50);
        frames(80,5000.);
        frames(60,1000./45.);
        assert(scale==50);
        frames(1400,1000./45.);
        assert(scale==120);
    }
}
