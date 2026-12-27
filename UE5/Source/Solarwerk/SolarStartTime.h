#pragma once
#include "SolarLife.h"

namespace solar
{
// A disposable form, shared by live operation and the independent trials.
// No key or pointer action writes to the running simulation before approval.
struct StartTimeDraft
{
    enum Field { Day, Month, Year, Hour, Minute, Fields };
    int value[Fields]{};
    int focus=Day, typed=0;
    bool open=false, confirm=false, failed=false;

    void show(int y,int m,int d,double h)
    {
        const int time=Life::minuteOfDay(h);
        *this={{d,m,y,time/60,time%60},Day,0,true};
    }
    void select(int field)
    {
        focus=(field+Fields)%Fields;
        typed=0;
        failed=false;
    }
    int limit(int field) const
    {
        switch(field)
        {
        case Day: return Life::monthLength(value[Year],std::clamp(value[Month],1,12));
        case Month: return 12;
        case Year: return 9998;
        case Hour: return 23;
        default: return 59;
        }
    }
    bool valid(int field) const
    {
        return value[field]>=(field<Hour?1:0) && value[field]<=limit(field);
    }
    double time() const { return (value[Hour]*60+value[Minute])/60.; }
    bool valid() const
    {
        return valid(Hour) && valid(Minute) && Life::validStart(value[Year],value[Month],value[Day],time());
    }
    void step(int field,int delta)
    {
        select(field);
        int& n=value[focus];
        const int lo=focus<Hour?1:0,hi=limit(focus);
        if(focus==Year || n<lo || n>hi) n=std::clamp(n+delta,lo,hi);
        else n=lo+(n-lo+delta+hi-lo+1)%(hi-lo+1);
        // Keep the intended day when possible, like the calendar jump.
        if(focus==Year || focus==Month) value[Day]=std::min(value[Day],limit(Day));
    }
    void digit(int n)
    {
        failed=false;
        const int width=focus==Year?4:2;
        if(!typed || typed>=width) { typed=0; value[focus]=0; }
        value[focus]=value[focus]*10+n;
        // Hold the typed day until the whole date is entered. In particular
        // 29.02 is temporarily invalid while the leap year is still pending.
        if(++typed==width && focus!=Minute) select(focus+1);
    }
    void erase()
    {
        failed=false;
        if(!typed && focus!=Day) select(focus-1);
        if(!typed) typed=focus==Year?4:2;
        value[focus]/=10;
        --typed;
    }
};
}
