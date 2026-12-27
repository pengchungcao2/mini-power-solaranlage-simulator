#pragma once

#include "SolarAC.h"

namespace solar
{
struct ACInput
{
    double x=0.,y=0.;
    bool cursor=false,pressed=false,down=false,reset=false;
    int direction=0;
};

// Transient controls for the last operation, in the same 1440 × 810 frame
// as the projected grip. No simulated household time elapses during a swap.
struct ACMate
{
    static constexpr double driveSeconds=1.1, testSeconds=1.7;
    double slide=0.,target=0.,test=0.,offsetX=0.,offsetY=0.;
    bool dragging=false,offAxis=false,failed=false;
    bool seated() const { return slide>=1.; }
    bool tested() const { return seated() && test>=1.; }
    bool hit(double x,double y) const
    {
        const double dx=x-acview::x(slide);
        return !seated() && dx>=-115. && dx<=175. && std::abs(y-acview::y(slide))<=94.;
    }
    void release()
    {
        dragging=offAxis=false;
        target=slide;
    }
    void advance(double dt,const ACInput& input)
    {
        const double elapsed=std::isfinite(dt)?std::clamp(dt,0.,.10):0.;
        if(!seated() && input.reset) { *this={}; return; }
        if(failed && (input.direction || (input.pressed && input.cursor && hit(input.x,input.y)))) failed=false;
        if(seated())
        {
            test=std::min(1.,test+elapsed/testSeconds);
            return;
        }
        if(input.pressed && input.cursor && hit(input.x,input.y))
        {
            dragging=true;
            offsetX=input.x-acview::x(slide);
            offsetY=input.y-acview::y(slide);
        }
        if(dragging)
        {
            if(!input.cursor) { release(); return; }
            offAxis=std::abs(input.y-offsetY-acview::y(slide))>125.;
            if(offAxis)
            {
                target=slide;
                if(!input.down) release();
                return;
            }
            // Grip-relative motion prevents a click anywhere on the plug
            // from moving it. Dropping on the socket also seats a slow drag.
            const double travel=acview::x(1.)-acview::x(0.);
            const double distance=input.x-offsetX-acview::x(0.);
            target=std::clamp(distance/travel,0.,1.);
            if(target>.95 || (input.x>=acview::socketX-20. && target>.78)) target=1.;
            if(!input.down) dragging=false;
        }
        else if(input.direction)
        {
            target=std::clamp(slide+std::clamp(input.direction,-1,1)*elapsed/driveSeconds,0.,1.);
            if(target>1.-1.e-9) target=1.;
        }
        // A fast release still shows the motion, without allowing a large
        // frame delay to complete both the insertion and its self-test.
        slide+=std::clamp(target-slide,-elapsed*3.2,elapsed*3.2);
        if(seated()) { slide=1.; release(); }
    }
};
}
