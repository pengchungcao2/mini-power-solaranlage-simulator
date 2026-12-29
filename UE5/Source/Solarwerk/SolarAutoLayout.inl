#pragma once

namespace solar
{
// The existing same-surface relative pose is kept for the default aspect.
// Its explicit same-surface counterpart stores the centre in absolute
// coordinates just like a retrofit. Neither changes the rack azimuth.
inline void Build::locatePanel(int i,double u,double v,bool turned)
{
    auto& p=pose[i];
    p.site=turned?site:Site::Park;
    if(turned) { p.up=u; p.across=v; return; }
    p.up=p.across=0.;
    const auto origin=panelAnchor(i);
    p.up=(u-origin.u)/std::cos(pitch()*rad);
    p.across=v-origin.v;
}
inline bool Build::rotatePanel(int i)
{
    if(i<0 || i>=count || park() || panelSite(i)!=site || staged || standOffset!=0.) return false;
    const auto previous=pose[i];
    const auto at=panelAnchor(i);
    const bool turned=!transposed(i);
    // A framed module is too long to hang upright from the balcony railing.
    if(turned && balcony() && !balconyFits(length())) return false;
    locatePanel(i,at.u,at.v,turned);
    if(layoutOK()) return true;
    // Keep every other module fixed. First try a short slide to a boundary
    // or an adjacent bay, then a different row. No half-applied rotation.
    const auto box=panelBounds(site);
    const double halfU=vertical()?0.:extent(i,{1.,0.,0.}),halfV=extent(i,{0.,1.,0.});
    const double lo=box.lo+halfU,hi=box.hi-halfU,side=box.side-halfV;
    double best=1.e30;
    Pose result=previous;
    auto tryAt=[&](double u,double v)
    {
        if(lo>hi || side<0.) return;
        u=std::clamp(u,lo,hi);
        v=std::clamp(v,-side,side);
        const double du=(u-at.u)/std::cos(pitch()*rad),dv=v-at.v;
        const double distance=du*du+dv*dv;
        if(distance>=best) return;
        locatePanel(i,u,v,turned);
        if(!panelPositionOK(i) || !layoutOK()) return;
        best=distance;
        result=pose[i];
    };
    tryAt(at.u,at.v);
    for(double sign:{-1.,1.})
    {
        tryAt(at.u,side*sign);
        if(!balcony()) tryAt(sign<0.?lo:hi,at.v);
        for(int k=0;k<count;++k)
        {
            if(k==i || panelSite(k)!=site) continue;
            const auto other=panelAnchor(k);
            const double dv=halfV+extent(k,{0.,1.,0.})+(tile() && transposed(k)!=turned?12.:gap());
            tryAt(other.u,other.v+dv*sign);
            if(balcony() || fence()) continue;
            const double du=(vertical()?.5*(panelHeight(i)+panelHeight(k)):halfU+extent(k,{1.,0.,0.}))+rowGap();
            tryAt(other.u+du*sign,at.v);
        }
    }
    pose[i]=result;
    return best<1.e30;
}

inline int Build::fillSurface(int& areaCount,packing::Result* preview)
{
    areaCount=0;
    if(preview) preview->count=0;
    if(park() || count<1 || count>maxCount() || staged || standOffset!=0. ||
       panelCountOn(site)!=count || !dimensionsOK() || !zonesOK() || items<0 || items>capacity) return 0;
    const auto box=panelBounds(site);
    const double scale=vertical()?1.:std::cos(tilt()*rad);
    // Centres on a terrace and fence are pinned to their support. A facade
    // retains the existing permissible centre heights for each orientation.
    const bool pinned=fence() || balcony();
    const double defaultU=wall()?136.:fence()?92.:platform()+126.1-64.2*std::sin(tilt()*rad)+4.2*std::cos(tilt()*rad);
    packing::Sheet sheet{};
    sheet.bounds={box.lo,box.hi,-box.side,box.side};
    sheet.gap=gap();
    sheet.rowGap=rowGap();
    auto block=[&](double u,double v,double halfU,double halfV)
    {
        sheet.exclude({u-halfU,u+halfU,v-halfV,v+halfV});
    };
    auto obstacles=[&]()
    {
        for(int k=0;k<zones;++k)
        {
            const auto& z=zone[k];
            if(z.at.face==workFace()) block(z.at.u,z.at.v,z.halfU,z.halfV);
        }
        // The extra centimetre is the web planner's mounting allowance.
        if(roof())
        {
            const double extra=11.;
            if(!large() && !emptyLot)
            {
                if(tile()) block(494.,524.,51.+extra,52.+extra);
                else { block(926.,237.,47.+extra,53.+extra); block(860.,-284.,108.+extra,79.+extra); }
            }
            for(int k=0;k<items;++k)
            {
                const auto& d=decor[k];
                if(d.rooftop()) block(d.at.u,d.at.v,depthOf(d)+extra,d.width()+extra);
            }
        }
        const auto device=unitAnchor();
        if(!vertical() && device.face==workFace())
            for(int s=0;s<(luna()?2:stationCount());++s)
                block(device.u,device.v+stationOffset(s),32.,51.);
        if(!vertical() && hasACStore())
        {
            const auto storageAt=acStoreAnchor();
            if(storageAt.face==workFace()) block(storageAt.u,storageAt.v,32.,51.);
        }
    };
    const packing::Row shapes[]={{height()*scale,width(),false},{width()*scale,height(),true}};
    packing::Result layout{};
    int surface=0;
    if(vertical())
    {
        for(const auto& shape:shapes)
        {
            sheet.used=0;
            const double seat=balcony() && shape.turned?
                defaultU-.5*(shape.depth-height())*std::sin(tilt()*rad):defaultU;
            const double low=pinned?seat:box.lo,high=pinned?seat:box.hi;
            sheet.bounds.lo=low-.5*shape.depth;
            sheet.bounds.hi=high+.5*shape.depth;
            obstacles();
            auto trial=sheet.arrange(&shape,1,maxCount());
            if(trial.count>layout.count) layout=trial;
            surface=std::max(surface,sheet.count(&shape,1));
        }
    }
    else
    {
        obstacles();
        layout=sheet.arrange(shapes,2,maxCount());
        surface=sheet.count(shapes,2);
    }
    // The preview and the placement stop at the limit of one installation.
    // The surface count does not: it is what the roof itself would take.
    layout.surface=surface;
    areaCount=layout.count;
    if(preview) *preview=layout;
    // Recompute input capacity for each count: some devices change to
    // parallel branch wiring only when a fifth panel is present. Neither
    // resize the house nor silently replace the customer's chosen device.
    for(int n=areaCount;n>0;--n)
    {
        Build trial=*this;
        trial.count=n;
        if(trial.large()!=large())
        {
            trial.housePlanned=true;
            trial.houseLarge=large();
        }
        if(!trial.systemOK() || n>trial.inputs() || (tigoMask>>n)!=0) continue;
        for(int i=0;i<energy::maxPanels;++i)
        {
            trial.pose[i]={};
            trial.lines[i]={};
            trial.lines[i].port=i;
            if(i>=n) continue;
            const auto slot=layout.slots[i];
            trial.locatePanel(i,slot.u,slot.v,slot.turned);
        }
        if(trial.groupedPV()) trial.groupNearby();
        // Socket count alone can admit unsafe parallel strings. Apply
        // the order's MPPT gate to each candidate before accepting it.
        if(pvplan::plan(trial).unsafe() || !trial.layoutOK() || !tigoLayoutOK(trial) ||
           trial.wireLength()<0.) continue;
        *this=trial;
        return n;
    }
    return 0;
}
}
