#pragma once

#include "SolarModel.h"
#include "SolarGridCharging.h"
#include "SolarPowerSetting.h"

// The phone is a controller for the existing installation. No duplicate
// copy of any setting, meter, service ticket or household clock lives here.
namespace solarphone
{
struct Area
{
    float x,y,w,h;
    constexpr float center() const { return x+w*.5f; }
    constexpr float mid() const { return y+h*.5f; }
    constexpr bool hit(float u,float v) const { return u>=x && u<x+w && v>=y && v<y+h; }
};
constexpr int liveView=11;
constexpr Area launch{968,91,212,46},status{356,91,150,46};
constexpr Area nav(int i) { return {95.f+i*139,636,133,50}; }
constexpr Area mode(int i) { return {95,250.f+i*71,411,62}; }
constexpr Area period(int i) { return {95.f+i*82,467,78,44}; }
constexpr Area adjust(int dir) { return {dir<0?95.f:455.f,468,51,48}; }
constexpr Area slider{154,468,293,48},pause{423,467,83,44},action{95,551,411,59};
constexpr Area history{110,550,381,69};
constexpr Area historyPage(int dir) { return {dir<0?98.f:465.f,520,38,29}; }
constexpr Area savings{305,545,201,79};
constexpr Area powerButton{364,148,132,34},powerCard{95,145,411,479};
constexpr Area powerTrack(int i) { return {126,236.f+109*i,349,48}; }
constexpr Area powerDock{110,422,381,44},powerReset{110,501,381,43},
    powerCancel{110,555,179,52},powerApply{300,555,191,52};
constexpr int windowDays(int period) { return period==1?7:period==2?30:0; }
constexpr float dayCenter(int i,int days) { return history.x+history.w*(1.f-(i+.5f)/days); }

// The clock keeps running while the user holds the chart. The paired bars,
// dates and amounts all come from the same press, even across a midnight
// or a full rollover of the history buffer at the highest playback speed.
struct Trend
{
    struct Day
    {
        int year=0,month=0,day=0;
        double pv=0.,used=0.,savings=0.;
    };
    static constexpr int capacity=solar::Life::RecentDays::capacity+1;
    static_assert(capacity>=30);
    Day days[capacity]{};
    int index=-1,count=0,span=0;
    bool active() const { return index>=0; }
    void close() { if(active()) *this={}; }
    static Day sample(const solar::Life& l,int i)
    {
        const auto row=l.reading(i);
        return {0,0,0,row.pv,row.used,row.savings};
    }
    void point(float x)
    {
        const float u=std::clamp((x-history.x)/history.w,0.f,1.f);
        index=span-1-std::min(span-1,int(u*span));
    }
    static Day date(const solar::Life& l,int ago)
    {
        int y=l.year-400*(ago/146097),m=l.month,d=l.day-ago%146097;
        while(d<=0 && y>0)
        {
            if(--m==0) { m=12; --y; }
            d+=solar::Life::monthLength(y,m);
        }
        return {y,m,d};
    }
    void begin(const solar::Life& l,int range,float x,int ago=0)
    {
        span=std::clamp(range,1,capacity);
        ago=std::clamp(ago,0,l.recent.size());
        count=std::min(span,l.recent.size()+1-ago);
        auto last=date(l,ago);
        int y=last.year,m=last.month,d=last.day;
        for(int i=0;i<span;++i)
        {
            auto& record=days[i];
            record=i<count?sample(l,ago+i):Day{};
            record.year=y;
            record.month=m;
            record.day=d;
            if(--d==0)
            {
                if(--m==0) { m=12; --y; }
                d=solar::Life::monthLength(y,m);
            }
        }
        point(x);
    }
};
inline bool canBackup(const solar::Game& g,const solar::Life& l)
{
    return l.active && l.outage() && !l.isolated && g.cfg.storage()>0.;
}
inline bool canAdjust(const solar::Game& g,const solar::Life& l)
{
    return l.active && !l.outage() && !l.pendingConnection() && !l.isolated && g.cfg.totalStorage()>0.;
}
// The completed year and its award have already settled. Start the new
// household clock in the player's chosen preview mode, without touching
// any previously running or restored household.
inline void startClock(solar::Game& g,solar::Life& l)
{
    if(!g.finished() || l.active) return;
    if(g.cfg.totalStorage()>0.) g.settledPolicy=g.meter.policy;
    l.begin(g.cfg,g.settledPolicy,2027,1,1,9.);
}

// Draft edits stay on the phone until Apply. The right end follows the
// hardware after a swap, without turning its current rating into a cap.
struct Power
{
    bool visible=false,dock=false;
    int focus=0,held=-1,limit[2]{};
    static int maximum(const solar::Build& b,int i)
    {
        return int(std::floor(i?b.storageDischargeW():b.storageChargeW()));
    }
    static int minimum(int top) { return std::min(solar::powercontrol::minimumW,top); }
    int value(int i,int top) const { return limit[i]?std::min(limit[i],top):top; }
    void open(const solar::Build& b)
    {
        *this={};
        visible=true;
        dock=b.powerDock() && solar::powercontrol::tariffDock();
        if(solar::powercontrol::input()) limit[0]=int(solar::powercontrol::charge(maximum(b,0)));
        if(solar::powercontrol::output()) limit[1]=int(solar::powercontrol::discharge(maximum(b,1)));
    }
    void defaults() { limit[0]=limit[1]=0; dock=false; focus=0; held=-1; }
    void step(const solar::Build& b,int dir,int increment)
    {
        if(focus==2) { if(b.powerDock()) dock=dir>0; return; }
        const int top=maximum(b,focus);
        const int next=std::clamp(value(focus,top)+dir*increment,minimum(top),top);
        limit[focus]=next==top?0:next;
    }
    void point(const solar::Build& b,float x)
    {
        if(held<0) return;
        const auto track=powerTrack(held);
        const int top=maximum(b,held),low=minimum(top);
        const float u=std::clamp((x-track.x)/track.w,0.f,1.f);
        const int next=low+int(std::lround((top-low)*double(u)));
        limit[held]=next==top?0:next;
    }
    void apply(solar::Game& g,solar::Life* l)
    {
        const auto before=solar::powercontrol::revision();
        solar::powercontrol::set(limit[0],limit[1],dock && g.cfg.powerDock());
        if(before!=solar::powercontrol::revision())
        {
            if(l) l->applyEnvironment(g.cfg);
            else g.review.display(g.cfg,g.meter);
        }
        *this={};
    }
};

enum class Destination { Stay, Close, Service, Start, Sun };
struct State
{
    int page=0,period=0;
    bool drag=false,scrub=false;
    // This is a replay selection, never an operating policy in the archive.
    bool compareGrid=false,editEnd=false;
    int gridRow=0;
    solar::gridcharge::Window interval{};
    Power power;
    Trend trend;
    // Pin a past page to its calendar date when playback crosses midnight.
    // A negative endpoint follows the live day.
    int lastDay=-1;
    int historyOffset(const solar::Life& l) const
    {
        const int ago=lastDay>=0?l.days-lastDay:0;
        return ago>0 && ago<=l.recent.size()?ago:0;
    }
    void turnHistory(const solar::Life& l,int dir)
    {
        const int span=windowDays(period);
        if(page || !span || l.pendingConnection()) return;
        const int next=historyOffset(l)-dir*span;
        if(next>l.recent.size()) return;
        trend.close();
        lastDay=next>0?l.days-next:-1;
    }
    void open()
    {
        const auto lastWindow=interval;
        *this={};
        interval=lastWindow;
    }
    bool canCompare(const solar::Game& g,const solar::Life* l) const
    {
        return page==1 && l && canAdjust(g,*l) && solar::gridcharge::device(g.cfg).supported;
    }
    void adjustHour(int dir)
    {
        int& endpoint=editEnd?interval.until:interval.from;
        do { endpoint=(endpoint+dir+24)%24; } while(!interval.valid());
        gridRow=1;
    }
    void select(int p)
    {
        page=std::clamp(p,0,2);
        power={};
        drag=scrub=compareGrid=false;
        trend.close();
    }
    // Review is a preview until the user actually starts the live clock.
    // Changing it must never re-award or subtract coins for the settled year.
    bool setMode(solar::Game& g,solar::Life* l,int index,int target=-1)
    {
        if(!g.finished() || g.cfg.totalStorage()<=0. || index<0 || index>2) return false;
        const auto next=solar::Policy(index);
        if(l)
        {
            if(!canAdjust(g,*l) || !l->dispatchMode(next,target<0?l->reservePercent:target)) return false;
            g.settledPolicy=g.meter.policy=next;
        }
        else
        {
            g.meter.policy=next;
            g.review.display(g.cfg,g.meter);
        }
        return true;
    }
    bool reserve(solar::Game& g,solar::Life& l,int value)
    {
        return setMode(g,&l,int(solar::Policy::Reserve),std::clamp(value,10,90));
    }
    Destination activate(const solar::Game& g,solar::Life* l)
    {
        if(page==2) return l?Destination::Service:Destination::Sun;
        if(page==1)
        {
            if(!l) return Destination::Start;
            if(canBackup(g,*l)) l->toggleBackup();
            else if(canCompare(g,l))
            {
                compareGrid=!compareGrid;
                drag=scrub=false;
            }
        }
        return Destination::Stay;
    }
    // One drag belongs to one control. Moving beyond the track clamps it
    // to the endpoint, without activating the button underneath the cursor.
    template<class ClockArea>
    Destination pointer(solar::Game& g,solar::Life* l,bool click,bool held,float x,float y,
                        const ClockArea& clock,bool policyHit)
    {
        if(!held || click) drag=scrub=false;
        if(compareGrid && !canCompare(g,l)) compareGrid=false;
        const int range=windowDays(period);
        const bool available=!page && range && l && !l->pendingConnection();
        if(!available || !held || click || trend.span!=range) trend.close();
        if(available && click)
            for(int dir:{-1,1}) if(historyPage(dir).hit(x,y))
            {
                turnHistory(*l,dir);
                return Destination::Stay;
            }
        if(available && click && history.hit(x,y))
        {
            trend.begin(*l,range,x,historyOffset(*l));
            return Destination::Stay;
        }
        if(trend.active()) { trend.point(x); return Destination::Stay; }
        if(click)
        {
            for(int i=0;i<3;++i)
                if(nav(i).hit(x,y)) { select(i); return Destination::Stay; }
            if(status.hit(x,y)) { select(2); return Destination::Stay; }
            if(page==0 && policyHit && g.cfg.totalStorage()>0.) { select(1); return Destination::Stay; }
            if(page==1)
            {
                if(compareGrid)
                {
                    for(int i=0;i<3;++i) if(mode(i).hit(x,y)) gridRow=i;
                    if(slider.hit(x,y)) editEnd=!editEnd;
                    for(int dir:{-1,1}) if(adjust(dir).hit(x,y)) adjustHour(dir);
                    if(action.hit(x,y)) return activate(g,l);
                    return Destination::Stay;
                }
                if(savings.hit(x,y) && canCompare(g,l)) return activate(g,l);
                for(int i=0;i<3;++i)
                    if(mode(i).hit(x,y)) { setMode(g,l,i); return Destination::Stay; }
                if(l && canAdjust(g,*l))
                {
                    for(int dir:{-1,1})
                        if(adjust(dir).hit(x,y))
                        {
                            reserve(g,*l,l->reservePercent+dir*5);
                            return Destination::Stay;
                        }
                    drag=slider.hit(x,y);
                }
            }
            if(page!=0 && action.hit(x,y)) return activate(g,l);
            if(!page && l)
            {
                for(int i=0;i<4;++i) if(solarphone::period(i).hit(x,y)) { period=i; lastDay=-1; }
                if(pause.hit(x,y)) l->running=!l->running;
            }
            if(!page && !l) scrub=clock.hit(x,y);
        }
        if(drag && l)
        {
            const double fraction=std::clamp((x-slider.x)/slider.w,0.f,1.f);
            if(!reserve(g,*l,10+int(std::lround(80.*fraction)))) drag=false;
        }
        if(scrub && !l)
        {
            g.review.hour=std::clamp(int((x-clock.x)*96/clock.w),0,95)*.25;
            g.review.running=false;
        }
        return Destination::Stay;
    }
};
}
