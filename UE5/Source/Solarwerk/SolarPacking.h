#pragma once
#include <algorithm>
#include <cmath>
#include "SolarEnergy.h"

namespace solar::packing
{
// Coordinates are centimetres in the plane of the roof. Ballasted racks
// supply their projected depths instead. U advances up the roof, V across.
struct Rect { double lo, hi, left, right; };
struct Slot { double u, v; bool turned; };
struct Row { double depth, width; bool turned; };
struct Result
{
    int count=0;
    Slot slots[energy::maxPanels]{};
    // Modules the surface itself takes, without the limit of one installation.
    int surface=0;
};
struct Sheet
{
    Rect bounds{};
    double rowGap=0.,gap=0.;
    static constexpr int limit=energy::maxScenery+24;
    Rect holes[limit]{};
    int used=0;

    // Keep sorted by left edge. Overlapping exclusion zones are united
    // while scanning a row, not subtracted repeatedly from the area.
    void exclude(Rect rect)
    {
        if(used>=limit || rect.hi<=bounds.lo || rect.lo>=bounds.hi ||
           rect.right<=bounds.left || rect.left>=bounds.right) return;
        int k=used++;
        while(k && holes[k-1].left>rect.left) { holes[k]=holes[k-1]; --k; }
        holes[k]=rect;
    }
    int row(double start,Row shape,Slot* out,int remaining) const
    {
        const double stride=shape.width+gap;
        double left=bounds.left;
        int n=0;
        for(int i=0;i<=used && n<remaining;++i)
        {
            if(i<used && (holes[i].lo>=start+shape.depth-.0001 || holes[i].hi<=start+.0001)) continue;
            const double right=i==used?bounds.right:std::min(holes[i].left,bounds.right);
            // Centre the actual row, even when the surface limit leaves
            // fewer slots than would fit across the full width.
            const int fit=std::min(remaining-n,int(std::floor((right-left+gap+.0001)/stride)));
            if(fit>0)
            {
                const double centre=.5*(left+right),u=start+.5*shape.depth;
                for(int j=0;j<fit;++j,++n)
                    if(out) out[n]={u,centre+(j-.5*(fit-1))*stride,shape.turned};
            }
            if(i<used) left=std::max(left,holes[i].right);
        }
        return n;
    }

    // Dynamic programming over mixed portrait and landscape rows. For any
    // given panel count only the lowest finishing edge is needed. A later
    // row can gain room only at the far edge of an obstacle. Storing the
    // predecessor instead of every full layout keeps the stack small.
    Result arrange(const Row* shapes,int kinds,int maximum) const
    {
        Result result{};
        maximum=std::min(maximum,energy::maxPanels);
        if(maximum<1 || bounds.lo>=bounds.hi || bounds.left>=bounds.right) return result;
        struct End { double edge=0.; int prev=-1,kind=-1; };
        End best[energy::maxPanels+1]{};
        best[0]={bounds.lo,0,-1};
        Slot scratch[energy::maxPanels]{};
        for(int n=0;n<maximum;++n)
        {
            if(best[n].prev<0) continue;
            const double low=best[n].edge+(n?rowGap:0.);
            for(int j=0;j<kinds;++j)
            {
                const auto shape=shapes[j];
                if(shape.depth<=0. || shape.width<=0.) continue;
                for(int i=-1;i<used;++i)
                {
                    const double start=i<0?low:holes[i].hi;
                    const double end=start+shape.depth;
                    if(start<low-.0001 || end>bounds.hi+.0001) continue;
                    const int placed=row(start,shape,scratch,maximum-n);
                    if(!placed) continue;
                    const int target=n+placed;
                    if(best[target].prev>=0 && best[target].edge<=end+.0001) continue;
                    best[target]={end,n,j};
                    result.count=std::max(result.count,target);
                }
            }
        }
        for(int n=result.count;n>0;)
        {
            const auto step=best[n];
            const auto shape=shapes[step.kind];
            row(step.edge-shape.depth,shape,result.slots+step.prev,n-step.prev);
            n=step.prev;
        }
        return result;
    }

    // The same search without positions and without the limit of forty
    // modules: how many the surface takes. A large roof holds more than
    // one installation can connect, and the customer should see both.
    static constexpr int ceiling=600;
    int count(const Row* shapes,int kinds) const
    {
        if(bounds.lo>=bounds.hi || bounds.left>=bounds.right) return 0;
        double edge[ceiling+1];
        bool reached[ceiling+1]{};
        edge[0]=bounds.lo;
        reached[0]=true;
        int most=0;
        for(int n=0;n<ceiling;++n)
        {
            if(!reached[n]) continue;
            const double low=edge[n]+(n?rowGap:0.);
            for(int j=0;j<kinds;++j)
            {
                const auto shape=shapes[j];
                if(shape.depth<=0. || shape.width<=0.) continue;
                for(int i=-1;i<used;++i)
                {
                    const double start=i<0?low:holes[i].hi;
                    const double end=start+shape.depth;
                    if(start<low-.0001 || end>bounds.hi+.0001) continue;
                    const int placed=row(start,shape,nullptr,ceiling-n);
                    if(!placed) continue;
                    const int target=n+placed;
                    if(reached[target] && edge[target]<=end+.0001) continue;
                    edge[target]=end;
                    reached[target]=true;
                    most=std::max(most,target);
                }
            }
        }
        return most;
    }
};
}
