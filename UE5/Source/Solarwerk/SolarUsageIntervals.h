#pragma once

#include <cmath>
#include <vector>

namespace solar::usage
{
// One constant household load within a local hour of the 365-day model.
// The list runs in meter order: a repeated autumn hour has two sets of
// readings and the skipped spring hour has none. Do not spread a short
// appliance cycle or a meter peak across an entire hour.
struct Interval
{
    int hour,minutes;
    double watts;
};
using Timeline=std::vector<Interval>;

inline double demandKWh(const Timeline& samples)
{
    double wh=0.;
    int previous=-1,minutes=0,spring=0,autumn=0;
    for(const auto& item:samples)
    {
        if(item.hour<0 || item.hour<previous || item.hour>=8760 || item.minutes<=0 || item.minutes>60 ||
           !std::isfinite(item.watts) || item.watts<0.) return -1.;
        if(item.hour!=previous)
        {
            if(previous>=0 && minutes!=60)
            {
                if(minutes!=120 || previous%24!=2 || ++autumn>1) return -1.;
            }
            if(item.hour!=previous+1 && (item.hour!=previous+2 || item.hour%24!=3 || ++spring>1)) return -1.;
            previous=item.hour;
            minutes=0;
        }
        // A step may end on an hour boundary but cannot overlap it, even
        // when two consecutive hours happen to have the same wall clock.
        if(item.minutes>60-minutes%60 || minutes>=120) return -1.;
        minutes+=item.minutes;
        wh+=item.watts*(item.minutes/60.);
    }
    return previous==8759 && minutes==60 && spring==autumn && std::isfinite(wh)?wh*.001:-1.;
}
}
