#pragma once

#include "SolarModel.h"

namespace solar
{
// A transient offset from the authored shot. No camera movement is ever
// written to the installation plan, the player position or the held part.
struct InstallView
{
    enum class Mode { Off, Walk, Align, Lift, Device, Wire, Branch, AC };
    Mode mode=Mode::Off;
    double yaw=0.,pitch=0.,lens=1.;
    double pointerX=0.,pointerY=0.;
    bool dragging=false;

    static Mode select(const Game& g,bool overview)
    {
        if(g.acView()) return Mode::AC;
        if(overview || g.stage!=Stage::Work || g.editing || g.live() || g.detail ||
           g.meterPending() || g.cablePending() || g.phone) return Mode::Off;
        if(g.linkView()) return g.branchView()?Mode::Branch:Mode::Wire;
        if(g.mountView()) return Mode::Device;
        if(g.cfg.balcony() && (g.step==Step::Receive || g.step==Step::Carry || g.step==Step::Align))
            return Mode::Lift;
        if(g.step==Step::Align) return Mode::Align;
        return g.step>=Step::Frame && g.step<=Step::Unit?Mode::Walk:Mode::Off;
    }
    void enter(Mode next)
    {
        if(mode!=next) { *this={}; mode=next; }
    }
    bool orbiting() const { return mode!=Mode::Off && mode!=Mode::Walk; }
    bool moved() const { return yaw!=0. || pitch!=0. || lens!=1.; }
    void adjust(double dx,double dy,int wheel,bool reset)
    {
        if(reset) { yaw=pitch=0.; lens=1.; dragging=false; return; }
        if(mode==Mode::Off) return;
        if(orbiting())
        {
            const double arc=mode==Mode::AC?18.:mode==Mode::Wire?34.:mode==Mode::Branch?41.:64.;
            const double tilt=mode==Mode::AC?15.:mode==Mode::Wire?24.:36.;
            yaw=std::clamp(yaw+dx*.27,-arc,arc);
            pitch=std::clamp(pitch+dy*.22,-tilt,tilt);
        }
        // Optical zoom cannot drive the eye through glass, a plug or a wall.
        if(wheel) lens=std::clamp(lens*std::pow(1.115,wheel),mode==Mode::AC?.79:mode==Mode::Branch?.69:.56,
            mode==Mode::AC || mode==Mode::Walk?1.19:1.41);
    }
    double fov(double original) const { return std::clamp(original*lens,21.,109.); }

    V branchAim(const routing::BranchPair& pair) const
    {
        // Frame both polarities and the unseated tips as the lens narrows.
        // Centre on the complete group even when a different leg is chosen.
        const auto initial=pair.view().aim;
        const auto tips=(pair.inlet(0,0,0.)+pair.inlet(4*(pair.ways-1),0,pair.travel))*.5;
        const double mix=std::clamp(std::max({(1.-lens)/.26,std::abs(yaw)/41.,std::abs(pitch)/36.}),0.,1.);
        return initial+(tips-initial)*mix;
    }

    // Orbit a fixed radius around the workpiece. Constrain the camera to
    // the visible side of the panel and to the actual floor / pitch under it.
    V orbit(const Build& b,V eye,V aim,Face face,V normal={}) const
    {
        if(!orbiting() || (yaw==0. && pitch==0.)) return eye;
        const auto offset=eye-aim;
        const double radius=offset.size();
        if(radius<1.) return eye;
        const double bearing=std::atan2(offset.y,offset.x);
        const double elevation=std::atan2(offset.z,std::hypot(offset.x,offset.y));
        const auto home=b.house();
        const double side=offset.dot(normal);
        auto candidate=[&](double mix)
        {
            const double a=bearing+mix*yaw*rad;
            const double p=std::clamp(elevation+mix*pitch*rad,-87.*rad,87.*rad);
            return aim+V{std::cos(a)*std::cos(p),std::sin(a)*std::cos(p),std::sin(p)}*radius;
        };
        auto safe=[&](V at)
        {
            // A saved layout can start very close to a guard. Do not push
            // it through the opposite side to enforce an arbitrary margin.
            if((at-aim).dot(normal)*(side<0.?-1.:1.)<std::min(16.,std::abs(side)*.68)) return false;
            if(face==Face::Roof || face==Face::Rear)
                return at.z-home.roofZ(at.x)>=std::min(17.,eye.z-home.roofZ(eye.x));
            if(face==Face::Terrace)
                return at.x>=std::min(13.,eye.x) && at.x<=std::max(home.front-13.,eye.x) &&
                    std::abs(at.y)<=std::max(b.limits(face).side-11.,std::abs(eye.y)) &&
                    at.z>=std::min(b.platform()+18.,eye.z);
            if(Build::indoor(face))
                return at.z>=std::min(b.surface({face,0.,0.}).z+16.,eye.z);
            if(!b.park() && at.x>std::max(home.front-14.,eye.x)) return false;
            return at.z>=std::min(16.,eye.z);
        };
        const auto target=candidate(1.);
        if(safe(target)) return target;
        double lo=0.,hi=1.;
        for(int i=0;i<12;++i)
        {
            const double mid=(lo+hi)*.5;
            if(safe(candidate(mid))) lo=mid;
            else hi=mid;
        }
        return lo==0.?eye:candidate(lo);
    }
};

// The AC socket and the professional interlock share a horizontal track.
// Project its original drag coordinates into the rotated 16:9 shot and
// invert that same perspective when the player grabs the real 3D fitting.
struct ACFrame
{
    V eye,forward;
    double focal=0.,rightX=0.,upX=0.,radius=0.;
    struct Point { double x,y; };
    explicit ACFrame(const InstallView& view)
    {
        const double a=std::atan2(acview::forwardY,acview::forwardX)+view.yaw*rad;
        const double p=view.pitch*rad;
        const double pivot=acview::offset()/-acview::forwardY;
        radius=acview::distance-pivot*acview::forwardX;
        forward={std::cos(a)*std::cos(p),std::sin(a)*std::cos(p),-std::sin(p)};
        rightX=-std::sin(a);
        upX=std::cos(a)*std::sin(p);
        eye=V{-pivot,0.,6000.}-forward*radius;
        focal=720./std::tan(view.fov(acview::fov)*rad*.5);
    }
    Point project(double x) const
    {
        const double d=x-720.;
        const double axis=radius*d/(-acview::forwardY*acview::focal()-acview::forwardX*d);
        const double scale=focal*axis/(radius+forward.x*axis);
        return {720.+rightX*scale,405.-upX*scale};
    }
    Point unproject(double x,double y) const
    {
        const double d=x-720.;
        const double axis=radius*d/std::max(1.,rightX*focal-forward.x*d);
        return {720.-acview::forwardY*acview::focal()*axis/(radius+acview::forwardX*axis),
                y+d*upX/rightX};
    }
    ACInput input(ACInput action) const
    {
        const auto point=unproject(action.x,action.y);
        action.x=point.x;
        action.y=point.y;
        return action;
    }
};
}
