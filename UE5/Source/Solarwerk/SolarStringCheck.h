#pragma once

// Electrical fit of a PV array on one inverter or storage input.
// Plain C++20, no engine types, so the same check runs in the game, the
// report and the standalone tests. Volts, amperes, watts, degrees Celsius.
//
// A value of zero means "not in the data sheet yet". The check then answers
// Unknown for that rule. It never fills a gap with a typical value.
// This is a planning aid. It does not replace the installer's own check.
namespace solar::stringcheck
{
struct Module
{
    double pmax=0.,voc=0.,vmp=0.,isc=0.,imp=0.;
    // Temperature coefficients in percent per kelvin, as printed: Voc and
    // Pmax are negative, Isc is slightly positive.
    double vocPerK=0.,pmaxPerK=0.,iscPerK=0.;
    double noct=0.;
};

struct Input
{
    double vMax=0.;      // highest DC voltage the input survives
    double vStart=0.;    // start-up voltage
    double mpptMin=0.,mpptMax=0.;
    double iMax=0.;      // highest operating current the tracker accepts
    double iscMax=0.;    // highest array short-circuit current allowed
    double pMax=0.;      // DC power this input can use
};

struct Layout
{
    int series=1,parallel=1;
};

struct Site
{
    double coldest=-10.;       // cell temperature on a clear winter morning
    double hotAmbient=35.;     // summer afternoon air temperature
    double hotIrradiance=1000.;
};

enum class Level { Ok, Limited, Unsafe, Unknown };

struct Finding
{
    // Unsafe voltage or short-circuit current can damage the input.
    // Limited rules cost energy but do no harm.
    Level voltage=Level::Unknown,window=Level::Unknown,current=Level::Unknown;
    Level shortCircuit=Level::Unknown,power=Level::Unknown;
    double hotCell=0.;
    double vocCold=0.,vmpHot=0.,vmpCold=0.;
    double iOperating=0.,iShort=0.;
    double pArray=0.,pUsable=0.;
    // Share of the array's rated power above the input at standard test
    // conditions. It is not the yearly loss: that needs the hourly series.
    double clipShare=0.;

    // One answer for a badge: Unsafe first, then Unknown, then Limited.
    // A missing figure is never hidden behind "limited"; read the five
    // rules one by one for the detail.
    constexpr Level worst() const
    {
        Level Result=Level::Ok;
        const Level Rules[]={voltage,window,current,shortCircuit,power};
        for(Level Each:Rules)
        {
            if(Each==Level::Unsafe) return Level::Unsafe;
            if(Each==Level::Unknown) Result=Level::Unknown;
            else if(Each==Level::Limited && Result==Level::Ok) Result=Level::Limited;
        }
        return Result;
    }
    constexpr bool complete() const
    {
        return voltage!=Level::Unknown && window!=Level::Unknown && current!=Level::Unknown &&
            shortCircuit!=Level::Unknown && power!=Level::Unknown;
    }
};

constexpr double scaled(double AtStc,double PercentPerK,double Cell)
{
    return AtStc*(1.+PercentPerK*.01*(Cell-25.));
}

// NOCT model: the cell runs above the air by a rise proportional to the
// irradiance, calibrated at 800 W/m2 and 20 degrees air temperature.
constexpr double cellTemperature(double Ambient,double Irradiance,double Noct)
{
    return Ambient+(Noct-20.)/800.*Irradiance;
}

// Module power at an irradiance and cell temperature, before inverter limits.
constexpr double modulePower(const Module& M,double Irradiance,double Cell)
{
    const double Power=scaled(M.pmax,M.pmaxPerK,Cell)*Irradiance/1000.;
    return Power>0.?Power:0.;
}

// Rated power left after a number of years. The first year carries the
// initial loss, every later year the linear one. Both in percent.
constexpr double remainingShare(int Years,double FirstYearLoss,double YearlyLoss)
{
    if(Years<=0) return 1.;
    const double Left=1.-FirstYearLoss*.01-YearlyLoss*.01*(Years-1);
    return Left>0.?Left:0.;
}

constexpr Finding check(const Module& M,const Input& In,Layout L,Site S={})
{
    Finding F;
    if(L.series<1 || L.parallel<1) return F;
    const bool HasNoct=M.noct>0.;
    F.hotCell=HasNoct?cellTemperature(S.hotAmbient,S.hotIrradiance,M.noct):0.;

    // Open-circuit voltage rises in the cold. This is the hard limit.
    if(M.voc>0. && M.vocPerK!=0.)
    {
        F.vocCold=L.series*scaled(M.voc,M.vocPerK,S.coldest);
        if(In.vMax>0.) F.voltage=F.vocCold>In.vMax?Level::Unsafe:Level::Ok;
    }

    // The working voltage has to stay inside the tracker's range from a hot
    // roof to a cold one. Voc's coefficient stands in for Vmp's, which data
    // sheets rarely print. It is the smaller of the two, so the hot value
    // here is slightly optimistic. This is an approximation, not a measured
    // Vmp curve; show it as such wherever the window rule is explained.
    if(M.vmp>0. && M.vocPerK!=0. && HasNoct)
    {
        F.vmpHot=L.series*scaled(M.vmp,M.vocPerK,F.hotCell);
        F.vmpCold=L.series*scaled(M.vmp,M.vocPerK,S.coldest);
        if(In.mpptMin>0. && In.mpptMax>0.)
        {
            const double Floor=In.vStart>In.mpptMin?In.vStart:In.mpptMin;
            F.window=(F.vmpHot<Floor || F.vmpCold>In.mpptMax)?Level::Limited:Level::Ok;
        }
    }

    // Operating current above the tracker's limit is clipped, not dangerous.
    if(M.imp>0.)
    {
        F.iOperating=L.parallel*M.imp;
        if(In.iMax>0.) F.current=F.iOperating>In.iMax?Level::Limited:Level::Ok;
    }

    // The array's short-circuit current must stay under the input's rating.
    // Without the printed Isc coefficient the hot value cannot be worked
    // out, so the rule stays Unknown instead of assuming no rise.
    if(M.isc>0. && M.iscPerK!=0. && HasNoct)
    {
        F.iShort=L.parallel*scaled(M.isc,M.iscPerK,F.hotCell);
        if(In.iscMax>0.) F.shortCircuit=F.iShort>In.iscMax?Level::Unsafe:Level::Ok;
    }

    if(M.pmax>0.)
    {
        F.pArray=L.series*L.parallel*M.pmax;
        if(In.pMax>0.)
        {
            F.pUsable=F.pArray<In.pMax?F.pArray:In.pMax;
            F.clipShare=1.-F.pUsable/F.pArray;
            F.power=F.pArray>In.pMax?Level::Limited:Level::Ok;
        }
    }
    return F;
}

// Power the input passes on for a given array power at this moment.
constexpr double usable(const Input& In,double ArrayPower)
{
    if(ArrayPower<=0.) return 0.;
    return In.pMax>0. && ArrayPower>In.pMax?In.pMax:ArrayPower;
}
}
