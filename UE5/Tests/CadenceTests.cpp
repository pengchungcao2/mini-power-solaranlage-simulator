#include "../Source/Solarwerk/SolarCadence.h"
#include <cassert>
#include <initializer_list>
int main() {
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
