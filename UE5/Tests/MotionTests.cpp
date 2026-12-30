#include "../Source/Solarwerk/SolarMotion.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solarmotion;

template<std::size_t Rows, std::size_t Cols>
void checkLoop(const double (&keys)[Rows][Cols])
{
    // Both sides of the wrap must share the same position and tangent.
    constexpr double h=1.e-7;
    const auto at=detail::sample(keys,0.,true);
    const auto before=detail::sample(keys,1.-h,true);
    const auto after=detail::sample(keys,h,true);
    for(std::size_t j=0;j<Cols;++j)
    {
        assert(at[j]==keys[0][j]);
        assert(std::abs((after[j]+before[j]-2.*at[j])/h)<.01);
    }
    for(int i=-1000;i<=1000;++i)
    {
        const auto a=detail::sample(keys,i*.001,true);
        const auto b=detail::sample(keys,i*.001+1.,true);
        for(std::size_t j=0;j<Cols;++j) assert(std::abs(a[j]-b[j])<1.e-10);
    }
    assert(detail::sample(keys,-1.e-20,true)==at);
}

void checkContacts()
{
    auto priorRelease=releasePanel(-1.);
    assert(priorRelease.open==0. && priorRelease.clear==0. && priorRelease.pull==0. && priorRelease.travel==0.);
    for(int ms=0;ms<=500;++ms)
    {
        const auto v=releasePanel(ms*.001);
        assert(v.open>=priorRelease.open && v.clear>=priorRelease.clear && v.pull>=priorRelease.pull && v.travel>=priorRelease.travel);
        assert(v.travel==0. || (v.clear==1. && v.open==1.));
        assert(v.pull-priorRelease.pull<.008 && v.travel-priorRelease.travel<.003);
        priorRelease=v;
    }
    assert(priorRelease.pull==1. && priorRelease.travel==1.);
    for(double t:{-.1,0.,1.,1.1})
    {
        const double end=t>0.?1.:0.;
        for(int k=0;k<4;++k)
        {
            const auto foot=boot(k,t);
            assert(foot.Progress==end && foot.Lift==0. && foot.Side==0.);
            assert(foot.Pitch==0. && foot.Yaw==0.);
        }
        for(bool right:{false,true})
        {
            const auto hand=reach(right,t);
            assert(hand.Progress==end && hand.Side==0. && hand.Draw==0.);
            assert(hand.ElbowOut==0. && hand.ElbowDown==0.);
            const auto pick=pickup(right,t);
            assert(pick.Approach==end && pick.Close==end);
        }
        assert(std::abs(lift(t)-end)<1.e-10);
    }
    for(int i=1;i<=2000;++i)
    {
        const double t=i*.0005, last=(i-1)*.0005;
        for(int k=0;k<4;++k)
        {
            const auto foot=boot(k,t);
            assert(foot.Progress>=boot(k,last).Progress && foot.Lift>=0.);
            assert(foot.Progress==boot(k-4,t).Progress);
            assert(std::isfinite(foot.Side+foot.Lift+foot.Pitch+foot.Yaw));
        }
        for(bool right:{false,true})
        {
            const auto hand=reach(right,t);
            assert(hand.Progress>=reach(right,last).Progress);
            assert(std::isfinite(hand.Side+hand.Draw+hand.ElbowOut+hand.ElbowDown));
            const auto pick=pickup(right,t);
            assert(pick.Approach>=pickup(right,last).Approach);
            assert(pick.Close>=0. && pick.Close<=1.);
        }
        assert(lift(t)>=lift(last));
    }
}
void parcelTurns()
{
    constexpr double pi=3.141592653589793;
    for(bool single:{false,true})
    {
        double last[2]{};
        for(int i=0;i<=2000;++i)
        {
            const double t=i/2000.;
            int planted=0;
            for(int j:{0,1})
            {
                const auto foot=pairedStep(t,j!=0,single);
                assert(foot.Position>=last[j] && foot.Position<=1.);
                assert(foot.Lift>=0. && foot.Lift<=5.2);
                if(foot.Position==last[j] && foot.Lift==0.) ++planted;
                if(i==0 || i==2000) assert(foot.Position==t && !foot.Lift);
                last[j]=foot.Position;
            }
            assert(planted>=1 && last[1]>=last[0]);
        }
    }
    for(double half:{19.5,27.5})
    {
        const double r=ParcelPath::radius(half);
        assert(ParcelPath::pivot-ParcelPath::draw()-r==90.-half);
        for(int i=0;i<=2000;++i)
        {
            const ParcelPath path(i/2000.);
            if(path.Turn>0.) assert(path.Pull==1.);
            if(path.Walk>0.) assert(path.Turn==1.);
            const double angle=pi*(1.-path.Turn);
            // Bound the carton, lid, label and both extended handles versus
            // the entire side of the van, not just the width of the door.
            if(path.Pull==1. && path.Walk==0.)
            {
                const double nearest=path.pivot+r*std::cos(angle)-
                    (half+1.)*std::abs(std::cos(angle))-40.64*std::abs(std::sin(angle));
                assert(nearest>106.+9.);
            }
        }
        for(double gate:{-423.,-621.,-690.})
        {
            const double distance=std::hypot(gate+1230.-ParcelPath::start(half),-20.-ParcelPath::doorY);
            const int count=ParcelPath::steps(distance);
            assert(count>=4 && count<=10 && distance/count>=48. && distance/count<61.);
        }
    }
}
void parcelRelease()
{
    const ParcelRelease closed(0.),open(1.);
    assert(!closed.Open && !closed.Thumb && !closed.Lift && !closed.Free);
    assert(open.Walk==1. && open.Turn==1. && open.Free==1.);
    assert(open.Open>.6 && open.Open<.75 && open.Thumb==open.Open);
    auto last=closed;
    bool released=false,stagger=false;
    for(int i=1;i<=2000;++i)
    {
        const double t=i/2000.;
        const ParcelRelease pose(t*t*(3.-2.*t));
        assert(pose.Turn>=last.Turn && pose.Walk>=last.Walk);
        assert(pose.Free>=last.Free && pose.Lift>=last.Lift && pose.Away>=last.Away);
        assert(pose.Open>=0. && pose.Open<=1. && pose.Thumb<=pose.Open);
        if(pose.Thumb>0.) assert(pose.Lift>.28);
        if(pose.Away>0.) assert(pose.Lift>.60);
        if(pose.Turn>0.) assert(pose.Lift==1. && pose.Thumb>.6);
        if(pose.Walk>0.) assert(pose.Turn==1. && pose.Free==1.);
        const auto first=ParcelRelease::digit(pose.Open,0);
        const auto lastFinger=ParcelRelease::digit(pose.Open,3);
        assert(first>=lastFinger && lastFinger>=0. && first<=1.);
        stagger|=first>0. && lastFinger==0.;
        released|=lastFinger==1. && pose.Open==1. && pose.Thumb==1.;
        // At this sample rate the turn covers at most 1/500 of the
        // arc per tick. The original departure walk clock is unchanged.
        assert(pose.Turn-last.Turn<.002);
        assert(std::abs(pose.Walk-ParcelPath::progress(t,.46,1.,.10))<1.e-10);
        last=pose;
    }
    assert(released && stagger);
}
void parcelTake()
{
    bool lead=false;
    for(int i=1;i<=2000;++i)
    {
        const double t=i/2000.,prev=(i-1)/2000.;
        const ParcelTake take(t),last(prev);
        assert(ParcelPath::arrival(t)>=ParcelPath::arrival(prev));
        if(t>=.225) assert(ParcelPath::arrival(t)==1.);
        assert(take.Left>=last.Left && take.Right>=last.Right);
        lead|=take.Left-take.Right>.05;
        if(t>=.339 && t<=.363) assert(take.Open==1.);
        if(t>=.363) assert(take.Left==1. && take.Right==1.);
        assert(take.Thumb<=take.Open && take.Open>=0. && take.Open<=1.);
        if(take.raise(t)>0.) assert(!take.Open && !take.Thumb && t>ParcelPath::take);
        assert(take.raise(t)>=take.raise(prev) && take.lower(t)>=take.lower(prev));
        if(take.lower(t)>0.) assert(t>ParcelPath::stop);
    }
    assert(lead && ParcelTake::lower(1.)==1.);
}
void cartonClearance()
{
    constexpr double halfPi=1.5707963267948966;
    for(double h:{24.55,25.8,28.75,33.25,44.,45.2,58.9})
    for(double d:{39.,42.,55.,65.}) for(bool pallet:{false,true})
    for(double side:{-1.,1.}) for(int i=0;i<=1000;++i)
    {
        const CartonFold fold(i/1000.,side);
        if(fold.Face>0.) assert(fold.Wing==1.);
        if(fold.End>0.) assert(fold.Tab==1.);
        const double strap=std::max(16.5,h*.59);
        const double a=fold.End*CartonFold::endAngle(strap,pallet);
        const double b=fold.Face*halfPi;
        if(!pallet)
        {
            const double grip=1.45+(strap-1.45)*std::cos(a)-1.89*std::sin(a)-1.4;
            assert(grip>=0. && (i<1000 || grip<.085));
        }
        const double tab=a+fold.Tab*3.*halfPi;
        const double wing=b+fold.wingTurns(h,d)*halfPi;
        const double top=1.45+(h-1.15)*std::cos(b)-.84*fold.Wing*std::sin(b);
        const double end=1.45+(h-1.91)*std::cos(a)-.84*fold.Tab*std::sin(a);
        for(double tip:{0.,1.})
        {
            assert(top+.5*d*tip*std::sin(wing)-.5*std::abs(std::cos(wing))>0.);
            assert(end+12.8*tip*std::sin(tab)-.325*std::abs(std::cos(tab))>0.);
        }
    }
}
void parcelContacts()
{
    for(int count:{2,3,4,5,6,9,10,11,12}) for(bool reverse:{false,true})
    {
        double last[2]{};
        for(int i=0;i<=count*240;++i)
        {
            const double t=double(i)/(count*240.);
            int grounded=0;
            for(int side:{0,1})
            {
                const auto foot=parcelStep(t,count,side!=0,reverse);
                assert(foot.Position>=last[side] && foot.Position<=1.);
                assert(foot.Lift>=0. && std::isfinite(foot.Lift+foot.Pitch+foot.Side+foot.Yaw));
                assert(std::abs(foot.Position-t)*count<.56);
                if(i==0 || i==count*240) assert(foot.Position==t && !foot.Lift && !foot.Pitch);
                if(foot.Lift==0. && foot.Position==last[side]) ++grounded;
                last[side]=foot.Position;
            }
            assert(grounded>=1);
        }
    }
}
}

int main()
{
    using namespace solarmotion;
    checkLoop(data::Back);
    checkLoop(data::Pull);
    checkLoop(data::Ladder);
    checkLoop(data::Carry);
    checkLoop(data::Walk);
    checkContacts();
    parcelTurns();
    parcelTake();
    cartonClearance();
    parcelRelease();
    parcelContacts();
    std::puts("Motion OK: 5 cyclic paths, 4 steps, 2 ladder reaches and two-handed pickup/lift.");
}
