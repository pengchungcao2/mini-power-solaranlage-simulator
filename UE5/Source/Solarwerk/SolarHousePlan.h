#pragma once
#include "SolarLayout.h"
#include "SolarHouseTools.h"
#include "SolarHouseShape.h"

namespace solar
{
// The site plan is made before the panel count is known. A valid original
// layout is left untouched. If blocked, try rows from each side of the
// usable surface, skipping obstructed slots without changing the order.
inline bool Build::placeHousePanels()
{
    if(layoutOK()) return true;
    if(!housePlanned || !dimensionsOK() || !zonesOK() || count<1 || count>maxCount()) return false;
    for(int k=0;k<items;++k) if(!itemOK(k,true)) return false;
    auto next=*this;
    const auto box=panelBounds(site);
    const double half=vertical()?0.:panelHalfRun(0);
    const double stride=width()+gap();
    const double advance=vertical()?height()+rowGap():2.*half+rowGap();
    const double along=std::cos(pitch()*rad);
    const double lo=box.lo+half,hi=box.hi-half;
    const int columns=int(std::floor((2.*box.side+gap()+.001)/stride));
    if(columns<1 || lo>hi) return false;
    for(int strategy=0;strategy<6;++strategy)
    {
        int i=0;
        const double first=vertical()?panelAnchor(0).u:(strategy%2?hi:lo);
        const double start=box.side-.5*width();
        const double left=strategy<2?-.5*(columns-1)*stride:strategy<4?-start:start-(columns-1)*stride;
        for(int row=0;i<count && row<=count;++row)
        {
            double u=first+row*(strategy%2?-advance:advance);
            if(vertical() && row>0)
            {
                if(balcony() || row>1) break;
                u=strategy%2?hi:lo;
            }
            if(u<lo-.001 || u>hi+.001) break;
            for(int col=0;col<columns && i<count;++col)
            {
                next.pose[i]={};
                const auto centre=next.panelAnchor(i);
                next.pose[i].up=(u-centre.u)/along;
                next.pose[i].across=left+col*stride-centre.v;
                if(!next.panelPositionOK(i)) continue;
                // Keep clearance from the mounting hardware of any roof detail.
                if(roof() && hitsRoofObject(u,left+col*stride,half+10.,width()*.5+10.)) continue;
                ++i;
            }
        }
        if(i==count && next.layoutOK()) { *this=next; return true; }
    }
    return false;
}

struct HouseEditor
{
    HouseTools tools{};
    ShellDrag shell{}; // edge, rail and knob pulls on the outline (SolarHouseShape.h)
    int page=0, floor=0;
    bool active=false,drawing=false,dragging=false;
    Face face=Face::Roof;
    int selected=-1; // [0,capacity) is a roof object, otherwise a reserved patch
    Anchor origin{},cursor{};
    double grabU=0.,grabV=0.;
    // Corner and edge handles of the selected roof object or reserved
    // patch, clockwise from the upper left of the drawing. U grows up the
    // slope and V to the right. A drag changes the size in 5 cm steps.
    static constexpr int handleU[8]={1,1,1,0,-1,-1,-1,0};
    static constexpr int handleV[8]={-1,0,1,1,1,0,-1,-1};
    static constexpr int resizeStep=5;
    int handle=-1;
    NoPanelZone held{};
    static void selectHouse(Build& b)
    {
        b.housePlanned=true;
        b.houseLarge=b.roof() || b.site==Site::Garden;
        b.compactRows=true;
    }
    void begin(Build& b)
    {
        *this={};
        active=true;
        selectHouse(b);
        b.resetPose();
        face=b.workFace();
    }
    bool valid(const Build& b) const
    {
        if(!b.dimensionsOK() || !b.zonesOK() || !b.design.valid(b) || b.items<0 || b.items>buildPlanCapacity) return false;
        for(int i=0;i<b.items;++i)
            if(!b.decor[i].rooftop() || !b.itemOK(i,true)) return false;
        return true;
    }
    bool roofFace() const { return face==Face::Roof || face==Face::Rear; }
    bool roofObject(const Build& b) const
    {
        return selected>=0 && selected<b.items && b.decor[selected].rooftop() &&
            b.decor[selected].at.face==face;
    }
    bool resizeObject(Build& b,int axis,int cm) const
    {
        if(!roofObject(b) || (axis!=0 && axis!=1) || !Decor::validRoofSide(cm)) return false;
        auto& d=b.decor[selected];
        if((axis?d.roofLength():d.roofWidth())==cm) return false;
        auto& value=axis?d.roofLengthCm:d.roofWidthCm;
        const auto old=value;
        value=0;
        if(cm!=(axis?d.roofLength():d.roofWidth())) value=cm;
        if(b.itemOK(selected,true)) return true;
        value=old;
        return false;
    }
    static Anchor handleAt(const NoPanelZone& r,int k)
    {
        return {r.at.face,r.at.u+handleU[k]*r.halfU,r.at.v+handleV[k]*r.halfV};
    }
    // Take a handle of the current selection. The opposite edge or corner
    // stays where it is for the whole drag.
    bool grab(const Build& b,int k)
    {
        const auto r=rect(b,selected);
        if(k<0 || k>=8 || drawing || selected<0 || r.at.face!=face) return false;
        handle=k;
        held=r;
        dragging=true;
        return true;
    }
    // Lengths along the pitch are true lengths for a roof window and a
    // reserved patch, and a horizontal foot for a stack. The last valid
    // size is kept when the pointer asks for one that does not fit.
    bool stretch(Build& b,Anchor at)
    {
        if(handle<0 || handle>=8 || selected<0) return false;
        const bool object=selected<capacity;
        if(object?!roofObject(b):selected>=capacity+b.zones) return false;
        const auto limits=b.zoneBounds(face);
        const double edge=object?6.:0.;
        const double along=std::cos(b.inclination(face)*rad);
        const double perU=object && b.decor[selected].item==Item::Chimney?1.:along;
        const double least=object?double(Decor::minRoofSide):10.;
        const double most=object?double(Decor::maxRoofSide):1.e9;
        auto side=[&](int dir,double lo,double hi,double pointer,double low,double high,double per,
                      double& centre,double& half,int& cm)
        {
            if(!dir) return;
            const double fixed=dir>0?lo:hi;
            const double room=(dir>0?high-fixed:fixed-low)/per;
            const double fit=std::min(most,std::floor(room/resizeStep+1.e-6)*resizeStep);
            // A reserved patch needs 10 cm in plan, which is more on the slope.
            const double smallest=object?least:std::ceil(least/per/resizeStep-1.e-6)*resizeStep;
            double size=std::round((dir>0?pointer-fixed:fixed-pointer)/per/resizeStep)*resizeStep;
            size=std::clamp(size,smallest,std::max(smallest,fit));
            cm=int(std::lround(size));
            half=.5*size*per;
            centre=fixed+dir*half;
        };
        double u=held.at.u,v=held.at.v,halfU=held.halfU,halfV=held.halfV;
        int lengthCm=0,widthCm=0;
        side(handleU[handle],held.at.u-held.halfU,held.at.u+held.halfU,at.u,
             limits.lo+edge,limits.hi-edge,perU,u,halfU,lengthCm);
        side(handleV[handle],held.at.v-held.halfV,held.at.v+held.halfV,at.v,
             -limits.side+edge,limits.side-edge,1.,v,halfV,widthCm);
        if(!object)
        {
            auto& z=b.zone[selected-capacity];
            const auto before=z;
            z={{face,u,v},halfU,halfV};
            if(b.zonesOK()) return before.at.u!=u || before.at.v!=v || before.halfU!=halfU || before.halfV!=halfV;
            z=before;
            return false;
        }
        auto& d=b.decor[selected];
        const auto before=d;
        // Zero keeps the original size, as in resizeObject.
        auto store=[](int& value,int cm,int original) { value=cm==original?0:cm; };
        Decor plain=d;
        plain.roofWidthCm=plain.roofLengthCm=0;
        if(lengthCm) store(d.roofLengthCm,lengthCm,plain.roofLength());
        if(widthCm) store(d.roofWidthCm,widthCm,plain.roofWidth());
        d.at={face,u,v};
        if(b.itemOK(selected,true))
            return before.at.u!=u || before.at.v!=v || before.roofWidth()!=d.roofWidth() || before.roofLength()!=d.roofLength();
        d=before;
        return false;
    }
    bool available(const Build& b,Face f) const
    {
        return f==b.workFace() || (b.has(f) &&
            (f==Face::Roof || f==Face::Rear || f==Face::Facade || (f==Face::Ground && !b.fence())));
    }
    void nextFace(const Build& b,int by)
    {
        for(int i=1;i<=5;++i)
        {
            const Face f=Face((int(face)+5+i*by)%5);
            if(available(b,f)) { face=f; break; }
        }
        selected=-1;
        dragging=drawing=false;
        handle=-1;
    }
    NoPanelZone rect(const Build& b,int index) const
    {
        if(index>=capacity && index<capacity+b.zones) return b.zone[index-capacity];
        if(index>=0 && index<b.items)
        {
            const auto& d=b.decor[index];
            return {d.at,b.depthOf(d),d.width()};
        }
        return {};
    }
    void cycle(const Build& b)
    {
        for(int i=1;i<=capacity+maxZones;++i)
        {
            const int k=(selected+i)%(capacity+maxZones);
            if(rect(b,k).at.face==face) { selected=k; break; }
        }
    }
    bool add(Build& b,Item type)
    {
        if(!roofFace() || (type!=Item::Chimney && type!=Item::Skylight) || b.items>=buildPlanCapacity) return false;
        const auto bounds=b.zoneBounds(face);
        const int idx=b.items++;
        for(double u:{.66,.35,.8,.5,.2,.9})
            for(double v:{.46,-.46,.0,.76,-.76,.21,-.21})
            {
                b.decor[idx]={type,{face,bounds.lo+(bounds.hi-bounds.lo)*u,bounds.side*v},idx};
                if(!b.itemOK(idx,true)) continue;
                selected=idx;
                dragging=drawing=false;
                return true;
            }
        --b.items;
        return false;
    }
    bool remove(Build& b)
    {
        if(selected<0) return false;
        if(selected<capacity) b.removeItem(selected);
        else if(selected<capacity+b.zones)
        {
            for(int k=selected-capacity+1;k<b.zones;++k) b.zone[k-1]=b.zone[k];
            --b.zones;
        }
        else return false;
        dragging=drawing=false;
        selected=-1;
        return true;
    }
    void start(const Build& b,Anchor at)
    {
        handle=-1;
        if(drawing) { origin=cursor=at; dragging=true; return; }
        selected=-1;
        // Solid details take priority when a reserved area also covers them.
        for(int kind=0;kind<2;++kind)
            for(int i=(kind?b.zones:b.items)-1;i>=0;--i)
            {
                const int idx=kind?capacity+i:i;
                const auto r=rect(b,idx);
                if(r.at.face!=face || std::abs(r.at.u-at.u)>r.halfU || std::abs(r.at.v-at.v)>r.halfV) continue;
                selected=idx;
                grabU=r.at.u-at.u;
                grabV=r.at.v-at.v;
                dragging=true;
                return;
            }
    }
    void place(Build& b,Anchor at)
    {
        const auto r=rect(b,selected);
        if(r.at.face!=face) return;
        const auto limits=b.zoneBounds(face);
        const double edge=selected<capacity?6.:0.;
        const double lo=limits.lo+r.halfU+edge,hi=limits.hi-r.halfU-edge;
        const double side=limits.side-r.halfV-edge;
        if(lo>hi || side<0.) return;
        const Anchor point{face,std::clamp(at.u,lo,hi),std::clamp(at.v,-side,side)};
        if(selected<capacity) b.decor[selected].at=point;
        else b.zone[selected-capacity].at=point;
    }
    void drag(Build& b,Anchor at)
    {
        if(!dragging) return;
        if(drawing) cursor=at;
        else if(handle>=0) stretch(b,at);
        else place(b,{face,at.u+grabU,at.v+grabV});
    }
    NoPanelZone preview() const
    {
        return {{face,(origin.u+cursor.u)*.5,(origin.v+cursor.v)*.5},
                std::abs(origin.u-cursor.u)*.5,std::abs(origin.v-cursor.v)*.5};
    }
    bool release(Build& b)
    {
        dragging=false;
        handle=-1;
        if(!drawing) return true;
        drawing=false;
        if(b.zones>=maxZones) return false;
        const auto z=preview();
        if(z.halfU<5. || z.halfV<5.) return false;
        b.zone[b.zones]=z;
        selected=capacity+b.zones++;
        return true;
    }
};

// Orthographic view of the selected plane. Dimensions along the pitch
// are converted to true lengths for drawing and back to X on input.
struct HouseMap
{
    Face face;
    Bounds area;
    double cosine,scale;
    HouseMap(const Build& b,Face shown):face(shown),area(b.zoneBounds(face)),
        cosine(std::cos(b.inclination(face)*rad)),
        scale(std::min(780./(2.*area.side),440.*cosine/(area.hi-area.lo))) {}
    float x(double v) const { return float(958.+v*scale); }
    float y(double u) const { return float(405.-(u-.5*(area.hi+area.lo))*scale/cosine); }
    bool inside(float px,float py) const
    {
        return px>=x(-area.side) && px<=x(area.side) && py>=y(area.hi) && py<=y(area.lo);
    }
    Anchor pick(float px,float py) const
    {
        return {face,std::clamp(.5*(area.hi+area.lo)+(405.-py)*cosine/scale,area.lo,area.hi),
                std::clamp((px-958.)/scale,-area.side,area.side)};
    }
};

// Half the side of a drawn handle, in canvas units. A small object keeps a
// free centre for moving, so its handles shrink with it.
inline float roofHandleReach(const NoPanelZone& r,const HouseMap& map)
{
    const double shown=2.*map.scale*std::min(r.halfV,r.halfU/map.cosine);
    return float(std::clamp(.28*shown,4.,9.));
}
// Handle under the pointer, or -1. Corners win over edge centres.
inline int roofHandle(const HouseEditor& e,const Build& b,const HouseMap& map,float px,float py)
{
    if(e.selected<0 || e.drawing || map.face!=e.face) return -1;
    const auto r=e.rect(b,e.selected);
    if(r.at.face!=e.face) return -1;
    const float reach=roofHandleReach(r,map);
    for(int first:{0,1})
    {
        int best=-1;
        float nearest=reach+.001f;
        for(int k=first;k<8;k+=2)
        {
            const auto a=HouseEditor::handleAt(r,k);
            const float away=std::max(std::abs(map.x(a.v)-px),std::abs(map.y(a.u)-py));
            if(away<nearest) { nearest=away; best=k; }
        }
        if(best>=0) return best;
    }
    return -1;
}
}
#include "SolarHouseShapeTools.h"
