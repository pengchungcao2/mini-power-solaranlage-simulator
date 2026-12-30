#include "SolarStepHold.h"
#include <cassert>
#include <cstdio>

int main()
{
    solar::StepHold hold;
    auto apply=[&](int id,float elapsed,bool fresh=false,bool down=true,int step=5)
    {
        hold.beginFrame();
        return hold.poll(id,fresh,down,elapsed,step);
    };
    assert(apply(-7,0.f,true)==1);
    assert(apply(-7,.34f)==0);
    assert(apply(-7,.37f)==1);
    assert(apply(-7,.38f)==0);
    assert(apply(-7,1.2f)==3);
    assert(apply(-7,2.1f)==5);
    assert(apply(-7,2.1f)==0);
    assert(apply(7,2.3f)==0 && apply(-7,2.6f)==0);
    assert(apply(7,0.f,true)==1 && apply(7,.5f)==1);
    assert(apply(7,.6f,false,false)==0 && apply(7,1.f)==0);
    assert(apply(7,0.f,true)==1 && apply(0,.1f)==0 && apply(7,.6f)==0);
    assert(apply(7,0.f,true)==1);
    hold.beginFrame(); // modal open, the arrow is not painted
    assert(apply(7,.8f)==0);
    assert(apply(7,0.f,true)==1 && apply(7,5.f,false,true,1)==1);
    assert(apply(7,.01f)==0 && apply(7,.9f)==0);
    assert(apply(7,0.f,true,false)==1 && apply(7,1.f)==0);
    std::puts("StepHold OK: tap, repeat, acceleration, frame stall, release, pointer exit, page exit, reset");
}
