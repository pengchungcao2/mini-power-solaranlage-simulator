#pragma once

#include <algorithm>
#include <cmath>
#include "SolarClimate.h"
#include "SolarLocalClimate.h"

// Presentation-only lunar ephemeris. The horizontal basis and local time
// convention match energy::Sky. Nothing here contributes to PV generation.
namespace solar::lunar
{
struct Position
{
    double south,west,up;    // topocentric unit vector, including lunar parallax
    double lit,phase;        // illuminated fraction and geocentric cycle (0 = new)
    double brightAngle;      // radians clockwise from local sky-up, looking at the moon
};

namespace detail
{
constexpr double rad=.017453292519943295;
inline double wrap(double degrees)
{
    return degrees-360.*std::floor(degrees/360.);
}

inline double daysFromJ2000(int year,int month,int day,double utcHour)
{
    // Proleptic Gregorian Julian day, relative to 2000-01-01 12:00 UTC.
    if(month<=2) { --year; month+=12; }
    const int century=year/100;
    return std::floor(365.25*(year+4716.))+std::floor(30.6001*(month+1.))+
           day+2-century+century/4-1524.5-2451545.+utcHour/24.;
}

struct Direction { double south,west,up; };
inline Direction horizontal(double lon,double lat,double obliquity,double sidereal,double phi)
{
    const double x=std::cos(lat)*std::cos(lon);
    const double y=std::cos(lat)*std::sin(lon)*std::cos(obliquity)-std::sin(lat)*std::sin(obliquity);
    const double z=std::cos(lat)*std::sin(lon)*std::sin(obliquity)+std::sin(lat)*std::cos(obliquity);
    const double meridian=x*std::cos(sidereal)+y*std::sin(sidereal);
    return {meridian*std::sin(phi)-z*std::cos(phi),x*std::sin(sidereal)-y*std::cos(sidereal),
            meridian*std::cos(phi)+z*std::sin(phi)};
}
}

// Truncated Meeus lunar series (Astronomical Algorithms, ch. 47).
// Intended for the visual sky. No atmospheric refraction or eclipse model.
inline Position position(int year,int month,int day,double hour,int city,const weather::LocalClimate& local)
{
    city=std::clamp(city,0,weather::cityCount-1);
    const bool fine=local.active(city);
    const double phi=(fine?local.latitude:weather::latitudes[city])*detail::rad;
    const double east=fine?local.longitude:weather::longitudes[city];
    // As in the simulation's solar clock, summer time covers April through October.
    const double offset=(fine?1.:weather::utc[city])+double((fine || weather::summer[city]) && month>=4 && month<=10);
    const double days=detail::daysFromJ2000(year,month,day,hour-offset);
    const double t=days/36525.;
    const double d=detail::wrap(297.8501921+445267.1114034*t-.0018819*t*t)*detail::rad;
    const double m=detail::wrap(357.5291092+35999.0502909*t-.0001536*t*t)*detail::rad;
    const double p=detail::wrap(134.9633964+477198.8675055*t+.0087414*t*t)*detail::rad;
    const double f=detail::wrap(93.2720950+483202.0175233*t-.0036539*t*t)*detail::rad;
    const double mean=detail::wrap(218.3164477+481267.88123421*t-.0015786*t*t);
    const double sun=detail::wrap(280.46646+36000.76983*t+.0003032*t*t+
        (1.914602-.004817*t)*std::sin(m)+.019993*std::sin(2*m)+.000289*std::sin(3*m));
    const double lon=mean+6.288774*std::sin(p)+1.274027*std::sin(2*d-p)+.658314*std::sin(2*d)+
        .213618*std::sin(2*p)-.185116*std::sin(m)-.114332*std::sin(2*f)+.058793*std::sin(2*d-2*p)+
        .057066*std::sin(2*d-m-p)+.053322*std::sin(2*d+p)+.045758*std::sin(2*d-m)-
        .040923*std::sin(m-p)-.034720*std::sin(d)-.030383*std::sin(m+p)+.015327*std::sin(2*d-2*f)-
        .012528*std::sin(p+2*f)+.010980*std::sin(p-2*f)+.010675*std::sin(4*d-p);
    const double lat=detail::rad*(5.128122*std::sin(f)+.280602*std::sin(p+f)+.277693*std::sin(p-f)+
        .173237*std::sin(2*d-f)+.055413*std::sin(2*d-p+f)+.046271*std::sin(2*d-p-f)+
        .032573*std::sin(2*d+f)+.017198*std::sin(2*p+f)+.009266*std::sin(2*d+p-f));
    const double distance=385000.56-20905.355*std::cos(p)-3699.111*std::cos(2*d-p)-
        2955.968*std::cos(2*d)-569.925*std::cos(2*p)+246.158*std::cos(2*p-2*d)-
        204.586*std::cos(m-2*d)-170.733*std::cos(p+2*d);
    const double tilt=(23.439291-.0130042*t)*detail::rad;
    const double theta=detail::wrap(280.46061837+360.98564736629*days+.000387933*t*t+east)*detail::rad;
    auto moon=detail::horizontal(lon*detail::rad,lat,tilt,theta,phi);
    const auto light=detail::horizontal(sun*detail::rad,0.,tilt,theta,phi);
    const double phase=detail::wrap(lon-sun)/360.;
    const double elongation=std::cos(lat)*std::cos((lon-sun)*detail::rad);
    const double ratio=distance/149597870.7;
    const double lit=.5+.5*(ratio-elongation)/std::sqrt(1.+ratio*ratio-2.*ratio*elongation);
    moon.up-=6371./distance;
    const double horizontal=std::hypot(moon.south,moon.west);
    const double norm=std::hypot(horizontal,moon.up);
    const double right=(light.west*moon.south-light.south*moon.west)*norm;
    const double above=light.up*horizontal*horizontal-(light.south*moon.south+light.west*moon.west)*moon.up;
    return {moon.south/norm,moon.west/norm,moon.up/norm,std::clamp(lit,0.,1.),phase,std::atan2(right,above)};
}

inline Position position(int year,int month,int day,double hour,int city)
{
    return position(year,month,day,hour,city,{});
}
}
