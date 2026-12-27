#pragma once

#include "SolarOrder.h"

namespace solar
{
// Abstract game actions only. The inventory, tool families and inspection
// icons refer to Stäubli MA273 (MC4-Evo 2). No live wiring or tool settings.
struct CableBench
{
    enum Action { Idle=-1, Tools, Cut, Strip, Crimp, Housing, Test };
    int run=0, phase=Idle, die=6;
    double pressure=0.;
    bool crimping() const { return phase==Crimp; }
    bool open() const { return phase!=Idle; }
    void choose(int mm)
    {
        if(phase==Tools && (mm==4 || mm==6 || mm==10)) die=mm;
    }
    Result advance(int runs,double seconds,bool fresh)
    {
        if(!open() || run>=runs) return Result::Inactive;
        if(!fresh && (!crimping() || pressure<=0.)) return Result::Inactive;
        if(phase==Tools && die!=6) return Result::Wrong;
        if(crimping())
        {
            pressure+=std::max(0.,seconds)/.53;
            if(pressure<1.) return Result::Ok;
            pressure=0.;
        }
        // The player works one sample end of the first red cable only.
        // The team completes the rest of the paid schedule automatically.
        if(phase==Test) { run=runs; phase=Idle; }
        else ++phase;
        return Result::Ok;
    }
};
}
