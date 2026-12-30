#include "../Source/Solarwerk/SolarOutletGuide.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using namespace solar::houseui;
    const auto clear=[](Button) {return false;};
    int checked=0;
    for(float x:{-800.f,12.f,249.f,440.f,509.f,860.f,1270.f,1400.f,1750.f})
    for(float y:{-320.f,62.f,171.f,320.f,534.f,746.f,785.f,1130.f})
    {
        const auto mark=OutletPin::place(x,y,clear);
        assert(mark.hit(mark.tag.center(),mark.tag.mid()));
        assert(!mark.hit(mark.tag.x-2.f,mark.tag.mid()));
        assert(mark.tag.x>=420.f && mark.tag.x+mark.tag.w<=1440.f);
        assert(mark.tag.y>=160.f && mark.tag.y+mark.tag.h<=770.f);
        assert(mark.edge==(mark.x!=x || mark.y!=y));
        ++checked;
    }
    const auto placed=OutletPin::place(900,480,[](Button p){return p.mid()<480;});
    assert(placed.x==900.f && placed.y==480.f && placed.tag.mid()>480.f);
    const auto hidden=OutletPin::place(900,480,[](Button){return true;});
    assert(!hidden.hit(0,0));
    std::printf("PASS %d positions, label collision fallback, occupied area\n",checked);
}
