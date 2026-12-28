#pragma once

#include "SolarModel.h"

// Reproducible free-play presets. They use the normal layout validator,
// channel solver, installation geometry and review lighting. No save data.
namespace solar::photo
{
enum class View { Empty, House, Roof, Balcony, Wire, Plan, Dusk, Count };
struct Lens
{
    V eye, aim;
    double horizontalFov;
};

inline Lens camera(View v)
{
    switch(v)
    {
        case View::Roof: return {{-443.,-489.,906.},{340.,-15.,511.},56.};
        case View::Balcony: return {{-559.,-349.,744.},{202.,43.,413.},61.};
        case View::Wire: return {{-730.,-415.,224.},{-34.,-139.,151.},60.};
        case View::Plan: return {{-1124.,-402.,855.},{112.,-26.,286.},69.};
        default: return {{-1513.,-1187.,747.},{425.,12.,314.},56.};
    }
}

inline bool arrange(Game& g,View v)
{
    if(v<View::Empty || v>=View::Count) return false;
    const bool balcony=v==View::Balcony;
    auto& b=g.cfg;
    const Build scene{balcony?Site::Balcony:Site::Tile,1,2,balcony?2:4};
    b=scene;
    g.start(true);
    if(b.roof())
    {
        g.step=Step::Climb;
        g.climb(rungCount);
    }
    if(!g.editing) return false;
    b.mount=balcony?Anchor{Face::Facade,465.,152.5}:v==View::Roof?
        Anchor{Face::Roof,463.,103.}:Anchor{Face::Ground,-96.,-141.};
    // The roof fixture's old outdoor socket is 15.758 m away. Use a
    // real ground-floor connection without moving the rack or the lens.
    if(v==View::Roof && !b.setOutlet({Face::EG,430.,260.})) return false;
    if(v!=View::Empty)
    {
        auto place=[&](Item type,double x,double y)
        {
            const int i=b.addItem(type);
            if(i<0) return false;
            b.decor[i].at={b.decor[i].rooftop()?Face::Roof:Face::Ground,x,y};
            return b.layoutOK();
        };
        if(!place(Item::Maple,303.,1119.) || !place(Item::House,1513.,1450.) ||
           !place(Item::Fir,1603.,-1092.) || !place(Item::Maple,2478.,57.) ||
           !place(Item::House,2698.,-837.) || !place(Item::Fir,804.,1647.) ||
           !place(Item::Maple,-297.,1657.) || !place(Item::House,-2493.,1359.) ||
           !place(Item::Maple,1748.,115.) || !place(Item::Maple,1200.,-991.) ||
           !place(Item::Fir,33.,1260.)) return false;
        if(!balcony && (!place(Item::Chimney,490.,-380.) || !place(Item::Skylight,412.,352.)))
            return false;
    }
    b.optimize(false);
    if(!g.commit(true)) return false;
    g.index=b.count;
    g.linkedMask=(1<<b.count)-1;
    g.links=g.routeCount();
    g.step=Step::Monitor;
    g.phone=false;
    if(v==View::Dusk)
    {
        g.finish();
        g.review.hour=21.4;
        g.review.running=false;
        g.review.display(b,g.meter);
    }
    if(v==View::Plan)
    {
        g.beginLayout();
        g.wiring=true;
        g.selected=0;
    }
    return b.layoutOK() && b.wireLength()>0.;
}
}

