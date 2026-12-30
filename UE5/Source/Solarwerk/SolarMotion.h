#pragma once

// Distance-driven retargeting. The four backward steps, two load shifts,
// alternating ladder reaches, lift and carry have independent time domains.
// End effectors are solved by the game in world or object space after sampling.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "SolarMotionData.h"

namespace solarmotion
{
namespace detail
{
template<std::size_t Rows, std::size_t Cols>
inline std::array<double,Cols> sample(const double (&keys)[Rows][Cols],double t,bool loop)
{
    // Cubic rotation/translation curves with shared slopes across the seam.
    // Clamp one-shot trajectories to each segment, with zero end velocities.
    const double phase=t-std::floor(t);
    const double u=loop?(phase<1.?phase*Rows:0.):std::clamp(t,0.,1.)*(Rows-1);
    const auto i=std::size_t(u);
    const auto prev=i?i-1:loop?Rows-1:0;
    const auto next=(i+1<Rows)?i+1:loop?0:Rows-1;
    const auto after=(next+1<Rows)?next+1:loop?0:Rows-1;
    const double f=u-double(i), b=f*f*(3.-2.*f), l=f*(1.-f)*(1.-f), r=f*f*(f-1.);
    std::array<double,Cols> result{};
    for(std::size_t j=0;j<Cols;++j)
    {
        const double a=keys[i][j], z=keys[next][j];
        const double da=prev==i?0.:.5*(z-keys[prev][j]);
        const double dz=after==next?0.:.5*(keys[after][j]-a);
        const double v=a+(z-a)*b+da*l+dz*r;
        result[j]=loop?v:std::clamp(v,std::min(a,z),std::max(a,z));
    }
    return result;
}
}

struct Stride
{
    double Travel, Rise, Shift, PelvisYaw, PelvisRoll;
    double Lean, Sway, ChestYaw, ChestRoll;
    double Knee[2], Elbow[2];
};

inline Stride stride(double step,double weight)
{
    const auto a=detail::sample(data::Back,step*.25,true);
    const auto p=detail::sample(data::Pull,step*.5,true);
    // The CMU pull uses a low grip. Retain its changes in effort and torso
    // counter-rotation around the standing posture required by the high bar.
    // X is along the route, Y up, Z towards the worker's anatomical left.
    return {
        .27*a[0]*weight, 1.24*a[1]*weight, .84*a[2]*weight,
        1.22*a[3]*weight, a[4]*weight,
        (.77*a[5]+.22*p[0])*weight, (.54*a[6]+.18*p[1])*weight,
        (.61*a[7]+.31*p[2])*weight, (.56*a[8]+.24*p[3])*weight,
        {.58*a[9]*weight,.58*a[10]*weight},
        {.019*p[4]*weight,.019*p[5]*weight}
    };
}

struct Boot
{
    double Progress, Lift, Side, Pitch, Yaw;
};

inline Boot boot(int step,double t)
{
    const int k=(step%4+4)%4;
    const auto& keys=k==0?data::Boot0:k==1?data::Boot1:k==2?data::Boot2:data::Boot3;
    const auto p=detail::sample(keys,t,false);
    // Pitch also raises the ankle above the toe of a rigid 29 cm work boot.
    // Retain the ankle path separately so it is not added twice.
    return {p[0],std::max(0.,p[1]),.69*p[2],.70*p[3],-.53*p[4]};
}

struct Reach
{
    double Progress, Side, Draw, ElbowOut, ElbowDown;
};

// A loaded courier has one foot in contact while the other travels to the
// next foothold. Express the advance in fractions of the actual route, so
// easing the carton through a start or stop cannot pull the sole along.
struct PlantedStep
{
    double Position, Lift, Side, Pitch, Yaw;
};
inline PlantedStep parcelStep(double progress,int steps,bool right,bool reverse=false)
{
    if(steps<=0) return {};
    const double n=double(steps),p=std::clamp(progress,0.,1.)*n,side=right?1.:0.;
    const double k=2.*std::floor((p+.5-side)*.5)+side;
    const double start=std::clamp(k-.5,0.,n),end=std::clamp(k+.5,0.,n);
    const double a=std::clamp(k-1.,0.,n),b=std::clamp(k+1.,0.,n);
    if(p>=end || end==start) return {b/n,0.,0.,0.,0.};
    const double t=std::clamp((p-start)/(end-start),0.,1.);
    // The source is backward walking. Reverse only the moving foot's
    // articulation for forward travel. Half-steps start and finish together.
    const auto sample=boot(int(k),reverse?t:1.-t);
    const double lift=4.*t*(1.-t)*(end-start);
    const double eased=t*t*(3.-2.*t);
    return {(a+(b-a)*eased)/n, .83*sample.Lift*lift+.94*lift*lift,
            sample.Side*lift,.68*sample.Pitch*lift,.8*sample.Yaw*lift};
}

// The box follows the hands around the standing courier. Use the same
// eased path for the camera, load, foot contacts and the two palms.
struct ParcelPath
{
    static constexpr double take=.379,first=.457,last=.579,stop=.916;
    static constexpr double pivot=225.,heel=7.5,doorY=-2.;
    double Pull,Turn,Walk;
    // Same approach distance, entry speed and stopping point. Unload the
    // brakes progressively so speed and acceleration both reach zero.
    static double arrival(double t)
    {
        const double x=std::clamp(t/.225,0.,1.);
        return 1.-(1.-x)*(1.-x)*(1.-x)*(1.+x);
    }
    static double progress(double t,double lo,double hi,double edge=.18)
    {
        const double x=std::clamp((t-lo)/(hi-lo),0.,1.);
        const double scale=1./(1.-edge);
        if(x<edge) return scale*x*x/(2.*edge);
        if(x>1.-edge) return 1.-scale*(1.-x)*(1.-x)/(2.*edge);
        return (x-.5*edge)*scale;
    }
    explicit ParcelPath(double t):
        Pull(progress(t,take,first)),Turn(progress(t,first,last)),Walk(progress(t,last,stop)) {}
    static double radius(double half) { return half+38.+heel; }
    static double start(double half) { return pivot+radius(half); }
    static double draw() { return pivot-38.-heel-90.; }
    static int steps(double distance) { return std::max(4,int(std::lround(distance/54.))); }
};

// One leading step, then one closing step, repeated for the half-turn.
// The outside heel clears the planted boot before its partner follows.
inline PlantedStep pairedStep(double travel,bool first,bool once=false)
{
    const double pairs=once?1.:2.;
    const double phase=2.*pairs*std::clamp(travel,0.,1.);
    const double base=phase<2.?0.:2.;
    const double t=std::clamp(phase-base-(first?0.:1.),0.,1.);
    const double wave=4.*t*(1.-t);
    return {(.5*base+t*t*(3.-2.*t))/pairs,5.2*wave*wave,0.,0.,0.};
}

// The return shot has already been eased by the camera. Unwarp its
// local clock so that the fingers release before the wrist moves off
// the handle, then distribute the same 2.28 seconds between turn and walk.
struct ParcelRelease
{
    double Open,Thumb,Lift,Away,Free,Turn,Walk;
    explicit ParcelRelease(double depart)
    {
        const double t=depart<=0.?0.:depart>=1.?1.:.5-std::sin(std::asin(1.-2.*depart)/3.);
        Open=ParcelPath::progress(t,0.,.062,.28);
        Thumb=ParcelPath::progress(t,.072,.155,.25);
        Lift=ParcelPath::progress(t,.033,.145,.3);
        Away=ParcelPath::progress(t,.099,.174,.3);
        Free=ParcelPath::progress(t,.112,.29,.26);
        Turn=ParcelPath::progress(t,.159,.46,.115);
        Walk=ParcelPath::progress(t,.46,1.,.10);
        // Keep a relaxed curl while walking, rather than a flat, rigid hand.
        Open*=1.-.33*ParcelPath::progress(t,.16,.335,.28);
        Thumb=std::min(Thumb,Open);
    }
    static double digit(double open,int index)
    {
        const double u=std::clamp((open-.042*index)/.87,0.,1.);
        return u*u*(3.-2.*u);
    }
};

inline Reach reach(bool right,double t)
{
    const auto& path=right?data::ReachRight:data::ReachLeft;
    const auto p=detail::sample(path,t,false);
    return {p[0],p[1],p[2],.046*p[3],.038*p[4]};
}

struct ViewOffset { double Forward, Side, Up; };
inline ViewOffset climb(double rung)
{
    const auto p=detail::sample(data::Ladder,rung*.5,true);
    // Stabilize the eye, keeping the recorded timing through weight transfer.
    return {-.65*p[2],.55*p[0],.26*p[1]};
}

// The fingers are still behind the near rim when alignment begins.
// Clear that rim before the panel turns, then lower the empty hands.
struct PanelRelease
{
    double open,clear,pull,travel;
};
inline PanelRelease releasePanel(double seconds)
{
    auto blend=[](double t){
        const double u=std::clamp(t,0.,1.);
        return u*u*(3.-2.*u);
    };
    return {blend(seconds/.055),blend(seconds/.080),blend((seconds-.045)/.19),
            std::clamp((seconds-.080)/.38,0.,1.)};
}

struct Pickup { double Approach, Close; };
inline Pickup pickup(bool right,double t)
{
    const auto p=detail::sample(data::Pickup,t,false);
    return {p[right?1:0],p[2]};
}

inline double lift(double t)
{
    const auto p=detail::sample(data::Raise,t,false);
    return .82*p[0]+.18*p[1];
}

// Separate the approach to each strap from finger closure. The recorded
// left hand leads slightly. Only move the parcel once both hands are shut.
struct ParcelTake
{
    double Left,Right,Open,Thumb;
    explicit ParcelTake(double t)
    {
        const double u=ParcelPath::progress(t,.339,.363);
        Left=pickup(false,u).Approach;
        Right=pickup(true,u).Approach;
        Open=ParcelPath::progress(t,.304,.337)*(1.-ParcelPath::progress(t,.363,.378));
        Thumb=Open*(1.-ParcelPath::progress(t,.36,.373));
    }
    static double raise(double t) { return lift(ParcelPath::progress(t,ParcelPath::take,.434)); }
    static double lower(double t) { return 1.-lift(1.-ParcelPath::progress(t,ParcelPath::stop,1.)); }
};

struct CartonFold
{
    double Face,End,Wing,Tab;
    static double crease(double t,double a,double b)
    {
        const double u=std::clamp((t-a)/(b-a),0.,1.);
        return u*u*(3.-2.*u);
    }
    explicit CartonFold(double t,double side)
    {
        // Peel the far flap first. Let the short sides follow under their
        // own weight, instead of rotating all eight panels in lockstep.
        const double lag=side>0.?.025:0.;
        Wing=crease(t,.048+lag,.447+lag);
        Tab=crease(t,.19+lag,.524+lag);
        Face=crease(t,.48+lag,.935+lag);
        End=crease(t,.555+lag,.966+lag);
    }
    static double endAngle(double strap,bool pallet)
    {
        // Hinge at 1.45 cm. A folded grip projects .41+1.48 cm plus its
        // 1.4 cm radius. Rest it on the support instead of burying it.
        return std::acos(pallet?0.:1.9/(strap-1.45));
    }
    double wingTurns(double height,double depth) const
    {
        // A short sleeve cannot accommodate a doubled-back lid. Let its
        // free edge continue outwards as the wall swings down.
        return height<depth*.5+1. ? 2.*Wing-Face : 3.*Wing;
    }
};

struct Load { double Forward, Side, Up, Roll, Eye; };
inline Load carried(double phase)
{
    constexpr double turn=6.283185307179586;
    const auto p=detail::sample(data::Carry,phase/turn,true);
    return {p[0],p[1],p[2],1.28*p[3],p[4]};
}

inline double eyeRise(double phase,bool loaded)
{
    constexpr double twoTurns=12.566370614359172;
    return loaded?carried(phase).Eye:.81*detail::sample(data::Walk,phase/twoTurns,true)[0];
}
}
