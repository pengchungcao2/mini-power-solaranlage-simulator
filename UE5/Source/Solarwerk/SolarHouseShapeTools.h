#pragma once
#include "SolarHousePlan.h"

// Geometry of the shell handles. Kept free of engine types so the same
// arithmetic runs in UE5/Tests/HouseShapeTests.cpp.
namespace solar
{
struct ShellPlan
{
    struct Tab
    {
        float x=0.f,y=0.f,w=0.f,h=0.f;
        bool hit(float px,float py) const { return px>=x && px<x+w && py>=y && py<y+h; }
        float midX() const { return x+w*.5f; }
        float midY() const { return y+h*.5f; }
    };
    struct Ghost { float left=0.f,top=0.f,right=0.f,bottom=0.f; double wide=0.,tall=0.; };

    static constexpr int minPitch=20,maxPitch=45,pitchStep=5;
    static constexpr int minHeight=-2,maxHeight=8;
    // Pitch rail in the gutter left of the plan.
    static constexpr float railX=529.f,railTop=268.f,railBottom=548.f;
    static constexpr float centreX=958.f,centreY=405.f; // HouseMap
    // Dial around the north arrow in the corner of the plan card.
    static constexpr float dialX=1333.f,dialY=142.f,dialRadius=19.f;

    HouseMap map;
    bool sides=false,slope=false,compass=false;
    ShellDrag::Along along=ShellDrag::Along::None;

    static Build with(const Build& b,int widthSteps,int depthSteps,int heightSteps,int angle)
    {
        Build next=b;
        next.widthStep=widthSteps;
        next.depthStep=depthSteps;
        next.heightStep=heightSteps;
        next.roofAngle=angle;
        return next;
    }
    static double span(const Build& b,Face face)
    {
        const auto area=b.zoneBounds(face);
        return area.hi-area.lo;
    }
    ShellPlan(const Build& b,Face face):map(b,face)
    {
        if(b.park()) return;
        // The faces on which the plan shows its north arrow.
        compass=face==Face::Roof || face==Face::Rear || (face==Face::Ground && !b.fence());
        slope=b.tile() && (face==Face::Roof || face==Face::Rear);
        const int w=b.widthStep<Build::maxWidthStep?b.widthStep+1:b.widthStep-1;
        if(w>=b.minWidthStep() && w<=Build::maxWidthStep)
            sides=std::abs(with(b,w,b.depthStep,b.heightStep,b.roofAngle).zoneBounds(face).side-map.area.side)>.01;
        const double now=map.area.hi-map.area.lo;
        const int d=b.depthStep<Build::maxDepthStep?b.depthStep+1:b.depthStep-1;
        const int h=b.heightStep<maxHeight?b.heightStep+1:b.heightStep-1;
        if(d>=b.minDepthStep() && d<=Build::maxDepthStep &&
           std::abs(span(with(b,b.widthStep,d,b.heightStep,b.roofAngle),face)-now)>.01)
            along=ShellDrag::Along::Depth;
        else if(std::abs(span(with(b,b.widthStep,b.depthStep,h,b.roofAngle),face)-now)>.01)
            along=ShellDrag::Along::Height;
    }
    bool offers(ShellDrag::Grip g) const
    {
        using Grip=ShellDrag::Grip;
        return g==Grip::Left || g==Grip::Right?sides:g==Grip::Top || g==Grip::Bottom?along!=ShellDrag::Along::None:
            g==Grip::Pitch?slope:g==Grip::Heading && compass;
    }
    float left() const { return map.x(-map.area.side); }
    float right() const { return map.x(map.area.side); }
    float top() const { return map.y(map.area.hi); }
    float bottom() const { return map.y(map.area.lo); }
    static float railY(int angle)
    {
        const float t=float(std::clamp(angle,minPitch,maxPitch)-minPitch)/float(maxPitch-minPitch);
        return railBottom-t*(railBottom-railTop);
    }
    // Drawn pill on the middle of an edge, or the knob on the rail.
    Tab mark(ShellDrag::Grip g,int angle=30) const
    {
        using Grip=ShellDrag::Grip;
        const float cx=(left()+right())*.5f,cy=(top()+bottom())*.5f;
        switch(g)
        {
        case Grip::Left: return {left()-4.f,cy-23.f,8.f,46.f};
        case Grip::Right: return {right()-4.f,cy-23.f,8.f,46.f};
        case Grip::Top: return {cx-23.f,top()-4.f,46.f,8.f};
        case Grip::Bottom: return {cx-23.f,bottom()-4.f,46.f,8.f};
        case Grip::Pitch: return {railX-9.f,railY(angle)-9.f,18.f,18.f};
        case Grip::Heading: return {dialX-dialRadius,dialY-dialRadius,2.f*dialRadius,2.f*dialRadius};
        default: return {};
        }
    }
    // Pointer area. It reaches mostly outwards, so a roof object lying
    // against the edge keeps nearly all of its own area.
    Tab grab(ShellDrag::Grip g,int angle=30) const
    {
        using Grip=ShellDrag::Grip;
        const auto m=mark(g,angle);
        switch(g)
        {
        case Grip::Left: return {m.x-13.f,m.y-8.f,20.f,m.h+16.f};
        case Grip::Right: return {m.x+1.f,m.y-8.f,20.f,m.h+16.f};
        case Grip::Top: return {m.x-8.f,m.y-13.f,m.w+16.f,20.f};
        case Grip::Bottom: return {m.x-8.f,m.y+1.f,m.w+16.f,20.f};
        case Grip::Pitch: return {railX-14.f,railTop-12.f,28.f,railBottom-railTop+24.f};
        case Grip::Heading: return {m.x-3.f,m.y-3.f,m.w+6.f,m.h+6.f};
        default: return {};
        }
    }
    ShellDrag::Grip at(float px,float py,int angle) const
    {
        using Grip=ShellDrag::Grip;
        for(Grip g:{Grip::Left,Grip::Right,Grip::Top,Grip::Bottom,Grip::Pitch,Grip::Heading})
            if(offers(g) && grab(g,angle).hit(px,py)) return g;
        return Grip::None;
    }
    // Take a handle. Lists what every step of the pulled value would give,
    // so the pull itself is a nearest-value search.
    void begin(ShellDrag& s,const Build& b,ShellDrag::Grip g) const
    {
        using Grip=ShellDrag::Grip;
        s.cancel();
        if(!offers(g)) return;
        s.grip=g;
        s.width=b.widthStep; s.depth=b.depthStep; s.height=b.heightStep; s.pitch=b.roofAngle;
        s.heading=b.headingDeg;
        s.from=map.area; s.scale=map.scale; s.cosine=map.cosine; s.along=along;
        s.first=s.count=0;
        if(g==Grip::Left || g==Grip::Right)
        {
            s.first=b.minWidthStep();
            s.count=std::min(32,Build::maxWidthStep-s.first+1);
            for(int i=0;i<s.count;++i)
                s.reach[i]=with(b,s.first+i,b.depthStep,b.heightStep,b.roofAngle).zoneBounds(map.face).side;
        }
        else if(g==Grip::Top || g==Grip::Bottom)
        {
            const bool deep=along==ShellDrag::Along::Depth;
            s.first=deep?b.minDepthStep():minHeight;
            s.count=std::min(32,(deep?Build::maxDepthStep:maxHeight)-s.first+1);
            for(int i=0;i<s.count;++i)
                s.reach[i]=span(deep?with(b,b.widthStep,s.first+i,b.heightStep,b.roofAngle):
                    with(b,b.widthStep,b.depthStep,s.first+i,b.roofAngle),map.face);
        }
    }
    // Canvas direction of the north arrow for a heading, as the plan draws it.
    static void north(int heading,float& dx,float& dy)
    {
        dx=-float(std::sin(heading*rad));
        dy=-float(std::cos(heading*rad));
    }
    // Follow the pointer on the frozen projection. `fine` turns the dial in
    // single degrees instead of five.
    static void pull(ShellDrag& s,float px,float py,bool fine=false)
    {
        using Grip=ShellDrag::Grip;
        if(s.knob>=0 || s.grip==Grip::None) return;
        if(s.grip==Grip::Heading)
        {
            const double x=double(px)-dialX,y=double(py)-dialY;
            if(x*x+y*y<36.) return; // too close to the hub to tell a direction
            const int unit=fine?1:5;
            const int turned=int(std::lround(std::atan2(-x,-y)/rad/unit))*unit;
            s.heading=((turned%360)+360)%360;
            return;
        }
        if(s.grip==Grip::Pitch)
        {
            const double t=std::clamp(double(railBottom-py)/double(railBottom-railTop),0.,1.);
            s.pitch=minPitch+pitchStep*int(std::lround(t*(maxPitch-minPitch)/pitchStep));
            return;
        }
        if(s.count<1 || s.scale<=0.) return;
        const bool wide=s.grip==Grip::Left || s.grip==Grip::Right;
        const double half=(s.from.hi-s.from.lo)*s.scale/(2.*s.cosine);
        const double target=wide?std::abs(double(px)-centreX)/s.scale:
            (s.grip==Grip::Top?centreY+half-double(py):double(py)-(centreY-half))*s.cosine/s.scale;
        int best=0;
        for(int i=1;i<s.count;++i)
            if(std::abs(s.reach[i]-target)<std::abs(s.reach[best]-target)) best=i;
        (wide?s.width:s.along==ShellDrag::Along::Depth?s.depth:s.height)=s.first+best;
    }
    // Outline of the proposal at the frozen scale, with its true size in cm.
    static Ghost ghost(const ShellDrag& s)
    {
        using Grip=ShellDrag::Grip;
        const bool wide=s.grip==Grip::Left || s.grip==Grip::Right;
        const bool tall=s.grip==Grip::Top || s.grip==Grip::Bottom;
        const int step=wide?s.width:s.along==ShellDrag::Along::Depth?s.depth:s.height;
        const int i=std::clamp(step-s.first,0,std::max(0,s.count-1));
        const double side=wide && s.count>0?s.reach[i]:s.from.side;
        const double run=tall && s.count>0?s.reach[i]:s.from.hi-s.from.lo;
        const double cosine=s.grip==Grip::Pitch?std::cos(s.pitch*rad):s.cosine;
        const double before=(s.from.hi-s.from.lo)*s.scale/(2.*s.cosine);
        const double length=run*s.scale/cosine;
        Ghost g;
        g.left=float(centreX-side*s.scale);
        g.right=float(centreX+side*s.scale);
        // The edge opposite the handle stays where it is drawn.
        g.top=float(s.grip==Grip::Top?centreY+before-length:s.grip==Grip::Bottom?centreY-before:centreY-length*.5);
        g.bottom=float(g.top+length);
        g.wide=2.*side;
        g.tall=run/cosine;
        return g;
    }
};

// Axis handles on the 3D model, in plan centimetres. The engine side only
// projects them to the screen.
struct ShellKnob
{
    double x=0.,y=0.,z=0.,ax=0.,ay=0.,az=0.;
    bool offered=false;
    static ShellKnob of(const Build& b,int index)
    {
        if(b.park()) return {};
        const auto h=b.house();
        const double mid=h.edgeZ*.55,peak=h.roofZ(h.ridge());
        switch(index)
        {
        case 0: return {h.ridge(),h.halfWidth,mid,0.,1.,0.,b.minWidthStep()<Build::maxWidthStep};
        case 1: return {h.ridge(),-h.halfWidth,mid,0.,-1.,0.,b.minWidthStep()<Build::maxWidthStep};
        case 2: return {h.back,0.,mid,1.,0.,0.,b.minDepthStep()<Build::maxDepthStep};
        case 3: return {h.left,0.,h.edgeZ,0.,0.,1.,true};
        case 4: return {h.ridge(),0.,peak,0.,0.,1.,b.tile()};
        default: return {};
        }
    }
    // Centimetres per step of the value a knob moves.
    static double unit(int index) { return index<2?Build::sizeStep*.5:index==2?Build::sizeStep:10.; }
    static void begin(ShellDrag& s,const Build& b,int index,float px,float py)
    {
        using Grip=ShellDrag::Grip;
        s.cancel();
        if(index<0 || index>=ShellDrag::knobs || !of(b,index).offered) return;
        constexpr Grip grips[]={Grip::Right,Grip::Left,Grip::Top,Grip::Bottom,Grip::Pitch};
        s.grip=grips[index];
        s.knob=index;
        s.width=b.widthStep; s.depth=b.depthStep; s.height=b.heightStep; s.pitch=b.roofAngle;
        s.heading=b.headingDeg;
        s.startX=px; s.startY=py;
        s.base=index<2?b.widthStep:index==2?b.depthStep:index==3?b.heightStep:b.roofAngle;
        const auto h=b.house();
        s.run=h.ridge()-h.left;
        s.rise=h.roofZ(h.ridge())-h.edgeZ;
    }
    // Pointer travel projected on the screen axis of the knob, in cm.
    static double travel(const ShellDrag& s,float px,float py)
    {
        if(s.knob<0) return 0.;
        const auto& k=s.view[s.knob];
        const double length=double(k.dx)*k.dx+double(k.dy)*k.dy;
        if(length<4.) return 0.; // the axis points at the camera
        return 100.*((px-s.startX)*k.dx+(py-s.startY)*k.dy)/length;
    }
    static void pull(ShellDrag& s,const Build& b,float px,float py)
    {
        if(s.knob<0) return;
        const double cm=travel(s,px,py);
        if(s.knob==4)
        {
            if(s.run<=1.) return;
            const double angle=std::atan2(std::max(0.,s.rise+cm),s.run)/rad;
            s.pitch=std::clamp(ShellPlan::pitchStep*int(std::lround(angle/ShellPlan::pitchStep)),
                ShellPlan::minPitch,ShellPlan::maxPitch);
            return;
        }
        const int next=s.base+int(std::lround(cm/unit(s.knob)));
        if(s.knob<2) s.width=std::clamp(next,b.minWidthStep(),Build::maxWidthStep);
        else if(s.knob==2) s.depth=std::clamp(next,b.minDepthStep(),Build::maxDepthStep);
        else s.height=std::clamp(next,ShellPlan::minHeight,ShellPlan::maxHeight);
    }
    // Where the knob would sit after the proposal, as travel in cm.
    static double offset(const ShellDrag& s)
    {
        if(s.knob<0) return 0.;
        if(s.knob==4) return s.run*std::tan(s.pitch*rad)-s.rise;
        const int now=s.knob<2?s.width:s.knob==2?s.depth:s.height;
        return (now-s.base)*unit(s.knob);
    }
};

inline bool shellChanged(const Build& b,const ShellDrag& s)
{
    return s.width!=b.widthStep || s.depth!=b.depthStep || s.height!=b.heightStep || s.pitch!=b.roofAngle ||
        s.heading!=b.headingDeg;
}

// The checks of the arrow fields in the same order. `trial` receives the
// proposed house and is what the caller installs when the result is OK.
inline ShellDrag::Check shellCheck(const Build& b,const HouseEditor& editor,const ShellDrag& s,Build& trial)
{
    using Check=ShellDrag::Check;
    trial=ShellPlan::with(b,s.width,s.depth,s.height,s.pitch);
    trial.headingDeg=((s.heading%360)+360)%360;
    if(!trial.dimensionsOK() || s.height<ShellPlan::minHeight || s.height>ShellPlan::maxHeight ||
       (b.tile() && (s.pitch<ShellPlan::minPitch || s.pitch>ShellPlan::maxPitch))) return Check::Limit;
    if(!trial.zonesOK()) return Check::Zone;
    if(!trial.refitLinkedRooms(b))
        return HouseDesign::allowed(HouseDesign::shellWidth(trial),HouseDesign::shellDepth(trial))?
            Check::Interior:Check::InteriorRange;
    if(!editor.valid(trial)) return Check::Outside;
    return Check::OK;
}
}
