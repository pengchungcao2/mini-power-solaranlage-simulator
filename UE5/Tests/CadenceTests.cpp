#include "../Source/Solarwerk/SolarCadence.h"
#include <cassert>
#include <initializer_list>
int main() {
    for(bool shared : {false,true}) for(bool quick : {false,true}) for(double cap : {24.,30.,32.}) {
        solarsettings::Cadence c;
        const int initial=shared?68:80;
        int scale=initial;
        const double expected=1000./cap;
        for(int i=0;i<240;++i) {
            scale=c.next(scale,expected*(i<120?1.:1.04),cap,shared,quick);
            assert(scale==initial);
        }
        for(int i=0;i<120;++i) scale=c.next(scale,expected*1.35,cap,shared,quick);
        assert(scale==50);
        for(int i=0;i<500;++i) scale=c.next(scale,expected,cap,shared,quick);
        assert(scale==initial);
    }
    for(bool shared : {false,true}) for(bool quick : {false,true}) {
        solarsettings::Cadence c;
        int scale=74;
        auto frames=[&](int count,double ms){while(count-->0)scale=c.next(scale,ms,45.,shared,quick);};
        frames(6,42.);
        frames(1,21.);
        frames(6,42.);
        assert(scale==74);
        frames(1,42.);
        assert(scale==(shared && quick?62:74));
        frames(1,0.);
        frames(6,42.);
        frames(1,500.);
        frames(6,42.);
        assert(scale==(shared && quick?62:74));
        frames(1,42.);
        assert(scale==(shared && quick?50:74));
        frames(50,42.);
        assert(scale==50);
    }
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
