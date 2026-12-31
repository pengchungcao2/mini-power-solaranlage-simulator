#pragma once
#include "SolarLife.h"
#include "SolarRenderWork.h"

// Shared visual inputs for the operating view and the comparison cameras.
// Weather has already been accounted for by the energy model at this point.
namespace solar::render
{
struct Conditions
{
    float rain,flakes,cloud,cover;
    bool hail;
    float dry() const { return 1.f-Sky(rain,flakes,cloud).cloud; }
};

inline Conditions conditions(const Life& clock,int city,energy::Irradiance mode)
{
    using SkyMode=energy::Irradiance;
    const bool automatic=mode==SkyMode::Typical;
    const bool ice=automatic && clock.hail;
    const auto daily=automatic && clock.active && !clock.snow && !ice?
        energy::visualWeather(city,clock.month-1,clock.day):mode;
    return {
        daily==SkyMode::Rain || ice?1.f:0.f,
        daily==SkyMode::Snow || (automatic && clock.snow && clock.meltHours>12.)?1.f:0.f,
        daily==SkyMode::Cloudy?1.f:0.f,
        mode==SkyMode::Snow?.94f:automatic?float(clock.snowCover()):0.f,
        ice
    };
}

// The climate grid contains precipitation and air temperature, not observed
// visibility. Use yesterday's moisture and this morning's cooling as a visual
// proxy. No dice per frame and no second attenuation of the PV weather input.
inline float mistPotential(int month,double hour,double airC,int previousWetTenths)
{
    if(month<1 || month>12 || (month>3 && month<11) || hour<=4. || hour>=11. ||
       !std::isfinite(airC) || airC>=5. || previousWetTenths<=20) return 0.f;
    const auto ramp=[](double t){
        t=std::clamp(t,0.,1.);
        return t*t*(3.-2.*t);
    };
    return float(ramp((5.-airC)/3.)*ramp((previousWetTenths-20.)/12.)*
        ramp(hour-4.)*ramp(11.-hour));
}
inline float morningMist(const Life& clock,energy::Irradiance choice)
{
    using SkyMode=energy::Irradiance;
    if(!clock.active || choice!=SkyMode::Typical || clock.weatherTest()!=SkyMode::Typical ||
       clock.hail || clock.snow || clock.month<1 || clock.month>12 ||
       (clock.month>3 && clock.month<11) || clock.hour<=4. || clock.hour>=11.) return 0.f;
    const int month=clock.month-1,city=clock.climateCity();
    const auto sky=energy::visualWeather(city,month,clock.day);
    if(sky==SkyMode::Rain || sky==SkyMode::Snow || sky==SkyMode::Cloudy) return 0.f;
    const int priorMonth=clock.day==1?(month+11)%12:month;
    const int priorDay=clock.day==1?weather::days[priorMonth]:clock.day-1;
    return mistPotential(clock.month,clock.hour,clock.airTemperature(),
        energy::record(city,priorMonth,priorDay)[3]);
}

// Both close-ups and installed systems must invalidate on time changes.
// A seek can also change the date or weather while the hour stays fixed.
inline int comparisonLight(const Life& clock)
{
    return ((((clock.year%1024)*12+clock.month)*32+clock.day)*288+int(clock.hour*12.))*5+
           int(clock.weatherTest());
}
}
