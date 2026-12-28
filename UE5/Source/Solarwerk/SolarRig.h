#pragma once

#include <vector>
#include "SolarRoofHook.h"

namespace solar
{
// Installation tasks, ordered across the whole work surface. Slots describe
// visible pieces in this model, not required quantities or structural designs.
enum class Part { RoofHook, Rail, Join, Carrier, HandrailHook, ShortRail, Arm, Bolt, Stone, Cable, Clip };
struct Piece
{
    Part type=Part::RoofHook;
    int panel=0, slot=0, partner=-1;
    bool covers(int i) const { return i==panel || i==partner; }
    V point(const Build& b) const
    {
        const int i=panel;
        const int side=slot%2?1:-1;
        switch(type)
        {
            case Part::RoofHook:
            {
                const auto socket=b.fixed(i,slot,Step::Bolts);
                const auto seat=roofhook::locate(b,i,socket.row*.25*b.panelHeight(i),b.hookPosition(i,side));
                return b.local(i,seat.seam,seat.trough,-8.3);
            }
            case Part::Rail:
            {
                const auto a=b.local(i,side*.25*b.panelHeight(i),0.,-1.6);
                return partner>=0?(a+b.local(partner,side*.25*b.panelHeight(partner),0.,-1.6))*.5:a;
            }
            case Part::Join: return b.local(i,side*.25*b.panelHeight(i)-2.27,b.panelWidth(i)*.5+1.1,-3.62);
            case Part::Carrier: return (b.foot(i,-1,side)+b.foot(i,1,side))*.5;
            case Part::HandrailHook: return b.handrailHook(i,side);
            case Part::ShortRail: return b.balconyRail(i,side);
            case Part::Arm: return (b.armEnd(i,side)+b.local(i,-b.holeU(),side*b.hookV(i),-4.4))*.5;
            case Part::Bolt: return b.fixed(i,slot,Step::Bolts).pos;
            case Part::Stone: return b.ballastBlock(i,slot);
            case Part::Cable: return (b.cableSeat(i,-1)+b.cableSeat(i,1))*.5;
            case Part::Clip: return b.cableSeat(i,side);
        }
        return {};
    }
};

struct Rig
{
    std::vector<Piece> pieces;
    int size=0, cursor=0;
    bool finished() const { return cursor>=size; }
    const Piece& active() const { return pieces[cursor]; }
    bool done(Part type,int panel,int slot=0) const
    {
        for(int k=0;k<cursor;++k)
            if(pieces[k].type==type && pieces[k].covers(panel) && pieces[k].slot==slot) return true;
        return false;
    }
    int progress(bool all) const
    {
        int n=0;
        for(int i=0;i<(all?size:cursor);++i) if(pieces[i].type==active().type) ++n;
        return n;
    }
    void plan(const Build& b)
    {
        size=cursor=0;
        pieces.clear();
        if(b.count<1 || b.count>energy::maxPanels) return;
        // A ballasted module uses two carriers, four bolts, four stones,
        // one harness and two clips. Grow on the heap for full roofs.
        pieces.reserve(13*b.count);
        auto add=[&](Part type,int panel,int slot,int partner=-1)
        {
            pieces.push_back({type,panel,slot,partner});
            ++size;
        };
        // KSENG 55103, pp. 5–8 and 10–14. The hooks and optional arms
        // attach to each frame before the crew lifts that panel over the rail.
        if(b.balcony())
        {
            for(int i=0;i<b.count;++i)
            {
                for(auto type:{Part::HandrailHook,Part::ShortRail,Part::Bolt,Part::Arm,Part::Cable,Part::Clip})
                {
                    if(type==Part::Arm && b.wallAngle==90) continue;
                    for(int j=0;j<(type==Part::Cable?1:2);++j) add(type,i,j);
                }
            }
            return;
        }
        auto pairs=[&](Part type,int amount)
        {
            for(int i=0;i<b.count;++i)
            {
                if(b.panelSite(i)==Site::Wall || b.panelSite(i)==Site::Fence) continue;
                if((type==Part::Carrier || type==Part::Stone) && !b.panelBallast(i)) continue;
                for(int j=0;j<amount;++j) add(type,i,j);
            }
        };
        auto sockets=[&](Part type)
        {
            for(int i=0;i<b.count;++i)
                if(type!=Part::RoofHook || b.panelSite(i)==Site::Tile)
                    for(int j=0;j<b.joints(i,Step::Bolts);++j) add(type,i,j);
        };
        if(b.panelCountOn(Site::Tile))
        {
            sockets(Part::RoofHook);
            // Each rail length supports one or two consecutive panels. The
            // butt joint belongs to the right end of the left section only.
            for(int i=0;i<b.count;++i)
                if(b.panelSite(i)==Site::Tile && b.adjacentCount(i,-1)%2==0)
                    for(int j=0;j<2;++j) add(Part::Rail,i,j,b.neighbor(i,1));
            for(int i=0;i<b.count;++i)
                if(b.sleeve(i)) for(int j=0;j<2;++j) add(Part::Join,i,j);
        }
        pairs(Part::Carrier,2);
        sockets(Part::Bolt);
        pairs(Part::Stone,4);
        pairs(Part::Cable,1);
        pairs(Part::Clip,2);
    }
};
}
