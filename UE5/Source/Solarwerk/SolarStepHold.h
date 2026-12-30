#pragma once

namespace solar
{
// Only an actual press arms repeat. Releasing, leaving the original arrow
// or re-entering the page with a different press cancels it.
struct StepHold
{
    int arrow=0;
    float last=0.f,next=0.f;
    bool sampled=false;

    void beginFrame()
    {
        if(!sampled) arrow=0;
        sampled=false;
    }

    int poll(int id,bool pressed,bool down,float seconds,int maxJump=1)
    {
        sampled=true;
        if(pressed)
        {
            arrow=down?id:0;
            last=seconds;
            next=seconds+.36f;
            return id?1:0;
        }
        if(!down || !id || arrow!=id || seconds<last)
        {
            arrow=0;
            return 0;
        }
        last=seconds;
        if(seconds<next) return 0;
        // Never replay missed clicks after a slow frame or layout rebuild.
        next=seconds+(seconds<.75f?.19f:seconds<1.1f?.14f:.11f);
        if(seconds<1.1f || maxJump<=1) return 1;
        return seconds<1.85f?(maxJump+1)/2:maxJump;
    }
};
}
