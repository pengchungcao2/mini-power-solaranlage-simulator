#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <unordered_map>
#include "SolarClimate.h"
#include "SolarCalendar.h"

// The calendar in SolarCalendar.h holds, for every civil date, the mean of
// five years (NASA POWER daily, 2021-2025). A mean of five days is a day that
// is neither clear nor overcast: within a month its totals vary by 11-32 %
// where single years vary by 35-60 %. Monthly and annual energy are right,
// but a small storage then fills a little every day, never overflows on a
// clear day and never stays empty through a dull week.
//
// This header gives the same months their daily spread back without a second
// data set. Per site and month:
//   1. The monthly mean clearness index K = sum(GHI) / sum(H0) comes from the
//      calendar itself (H0: extraterrestrial irradiation on the horizontal).
//   2. The daily clearness follows the distribution of Bendt, Collares-Pereira
//      and Rabl (1981) in the closed form of Hollands and Huget (1983), which
//      depends on K alone. Its upper end is held below the clearness of a
//      cloudless day at this latitude and season (Haurwitz 1945), so a clear
//      day in December is not brighter than the atmosphere allows.
//   3. The dates keep their order: the brightest date of the five-year mean
//      receives the highest quantile, the dullest the lowest. Rain and
//      temperature of the calendar stay on their dates.
//   4. The daily diffuse share follows Erbs, Klein and Duffie (1982).
//   5. Global and diffuse totals of every month are scaled back to the
//      calendar, so monthly and annual irradiation are unchanged.
// Nothing is drawn at random; the same site gives the same year every time.
// Months near the polar night, where H0 or K leave the range of the
// distribution, keep the five-year mean.
namespace solar::weather::spread
{
inline std::atomic<bool> useSpread{false};
// One thread may calculate with the other kind of year while the rest of
// the program keeps its choice: -1 follows the program, 0 the five-year
// mean, 1 the single year.
inline thread_local signed char ownChoice=-1;
inline bool enabled() { return ownChoice<0?useSpread.load(std::memory_order_relaxed):ownChoice>0; }
inline void setEnabled(bool on) { useSpread.store(on); }
// Run one calculation with the other kind of year and restore the choice.
struct Scope
{
    bool before;
    explicit Scope(bool on):before(enabled()) { setEnabled(on); }
    ~Scope() { setEnabled(before); }
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
};
// The same for the calling thread alone. A worker that calculates both
// kinds of year side by side never changes what the game itself shows.
struct Own
{
    signed char before;
    explicit Own(bool on):before(ownChoice) { ownChoice=on?1:0; }
    ~Own() { ownChoice=before; }
    Own(const Own&)=delete;
    Own& operator=(const Own&)=delete;
};

inline constexpr int first[]={0,31,59,90,120,151,181,212,243,273,304,334,365};
inline constexpr double pi=3.14159265358979323846;
struct Sun { double wh,sunset; };
// Extraterrestrial irradiation on the horizontal for one day, Wh/m², and the
// sunset hour angle in radians. Day of year from 1.
inline Sun outside(double latitude,int doy)
{
    const double phi=latitude*pi/180.;
    const double delta=23.45*pi/180.*std::sin(2.*pi*(284+doy)/365.);
    const double x=-std::tan(phi)*std::tan(delta);
    const double ws=x>=1.?0.:x<=-1.?pi:std::acos(x);
    const double orbit=1.+.033*std::cos(2.*pi*doy/365.);
    const double wh=24./pi*1361.*orbit*(std::cos(phi)*std::cos(delta)*std::sin(ws)+ws*std::sin(phi)*std::sin(delta));
    return {std::max(0.,wh),ws};
}
// Clearness of a cloudless day: Haurwitz global irradiance over the day
// divided by the extraterrestrial irradiation.
inline double cloudless(double latitude,int doy)
{
    const double phi=latitude*pi/180.;
    const double delta=23.45*pi/180.*std::sin(2.*pi*(284+doy)/365.);
    double ground=0.,top=0.;
    for(int i=0;i<96;++i)
    {
        const double w=((i+.5)*3.75-180.)*pi/180.;
        const double up=std::sin(phi)*std::sin(delta)+std::cos(phi)*std::cos(delta)*std::cos(w);
        if(up<=0.) continue;
        ground+=1098.*up*std::exp(-.057/up);
        top+=1361.*(1.+.033*std::cos(2.*pi*doy/365.))*up;
    }
    return top>0.?ground/top:0.;
}
// Upper end of the daily clearness in a month with the mean K.
inline double ceiling(double K,double clear) { return std::min(clear,.6313+.267*K-11.9*std::pow(K-.75,8.)); }
// Daily clearness at the cumulative share u of the days of a month with the
// mean clearness K and the upper end high. Lower bound .05 as in the source.
inline double clearness(double u,double K,double high)
{
    constexpr double low=.05;
    const double xi=(high-low)/(high-K);
    const double g=-1.498+(1.184*xi-27.182*std::exp(-1.5*xi))/(high-low);
    if(std::abs(g)<1e-6) return low+u*(high-low);
    const double a=std::exp(g*low),b=std::exp(g*high);
    return std::log(a-u*(a-b))/g;
}
// Share of the daily global irradiation that is diffuse.
inline double diffuseShare(double kt,double sunset)
{
    if(sunset<=81.4*pi/180.)
        return kt<.715?1.-.2727*kt+2.4495*kt*kt-11.9514*kt*kt*kt+9.3879*kt*kt*kt*kt:.143;
    return kt<.722?1.+.2832*kt-2.5557*kt*kt+.8448*kt*kt*kt:.175;
}
struct Year { int day[365][4]; };
inline void fill(Year& out,int city)
{
    const auto& mean=daily[city];
    for(int d=0;d<365;++d) for(int k=0;k<4;++k) out.day[d][k]=mean[d][k];
    const double latitude=sites[city].latitude;
    for(int m=0;m<12;++m)
    {
        const int from=first[m],count=first[m+1]-from;
        Sun sun[31];
        double top=0.,global=0.,diffuse=0.,least=1e9,clear=0.;
        for(int i=0;i<count;++i)
        {
            sun[i]=outside(latitude,from+i+1);
            clear+=cloudless(latitude,from+i+1)/count;
            top+=sun[i].wh;
            least=std::min(least,sun[i].wh);
            global+=mean[from+i][0];
            diffuse+=mean[from+i][1];
        }
        if(top<=0. || global<=0. || least<50.) continue;
        const double K=global/top;
        const double high=ceiling(K,clear);
        // A month that is cloudless throughout, or almost dark, has no spread to restore.
        if(K<=.08 || K>=high-.02) continue;
        int order[31];
        for(int i=0;i<count;++i) order[i]=i;
        std::stable_sort(order,order+count,[&](int a,int b)
            { return mean[from+a][0]*sun[b].wh<mean[from+b][0]*sun[a].wh; });
        double light[31],sky[31],sum=0.;
        for(int rank=0;rank<count;++rank)
        {
            const int i=order[rank];
            light[i]=clearness((rank+.5)/count,K,high)*sun[i].wh;
            sum+=light[i];
        }
        if(sum<=0.) continue;
        const double fit=global/sum;
        double skySum=0.;
        for(int i=0;i<count;++i)
        {
            light[i]*=fit;
            sky[i]=diffuseShare(std::min(.9,light[i]/sun[i].wh),sun[i].sunset)*light[i];
            skySum+=sky[i];
        }
        // Keep the month's diffuse total of the calendar. A day cannot have
        // more diffuse than global light, so the factor settles in a few rounds.
        double factor=skySum>0.?diffuse/skySum:0.;
        for(int round=0;round<8 && factor>0.;++round)
        {
            double capped=0.;
            for(int i=0;i<count;++i) capped+=std::min(light[i],factor*sky[i]);
            if(capped<=0.) break;
            factor*=diffuse/capped;
        }
        for(int i=0;i<count;++i)
        {
            out.day[from+i][0]=int(std::lround(light[i]));
            out.day[from+i][1]=int(std::lround(std::min(light[i],factor*sky[i])));
        }
    }
}
// The 365 days of one site. Built on first use; the address stays valid.
inline const Year& year(int city)
{
    static std::mutex guard;
    static std::unordered_map<int,std::unique_ptr<Year>> years;
    city=std::clamp(city,0,cityCount-1);
    std::lock_guard<std::mutex> lock(guard);
    auto& slot=years[city];
    if(!slot)
    {
        slot=std::make_unique<Year>();
        fill(*slot,city);
    }
    return *slot;
}
}
