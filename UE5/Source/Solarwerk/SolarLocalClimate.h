#pragma once
#include <cmath>

namespace solar::weather
{
// Value type on a plan, never the active location of the entire process.
// Monthly horizontal irradiation in kWh/m². Year zero is the five-year mean.
struct LocalClimate
{
    int source=-1,cell=-1,year=0;
    double latitude=0.,longitude=0.,ghi[12]{},dhi[12]{};
    bool operator==(const LocalClimate&) const = default;
    bool active(int city) const { return city>=0 && source==city && cell>=0; }
    bool valid() const
    {
        if(source<0 || cell<0 || cell>=654*866 || (year!=0 && (year<2021 || year>2025)) ||
           !(latitude>=47. && latitude<=56. && longitude>=5. && longitude<=16.)) return false;
        for(int m=0;m<12;++m)
            if(!(ghi[m]>0. && ghi[m]<=400. && dhi[m]>=0. && dhi[m]<=ghi[m])) return false;
        return true;
    }
    template<class Raw>
    static LocalClimate from(const Raw& raw,int station,double lat,double lon,int selectedYear)
    {
        if(selectedYear && (selectedYear<2021 || selectedYear>2025)) return {};
        LocalClimate value;
        value.source=station;
        value.cell=raw.cell;
        value.year=selectedYear;
        value.latitude=std::round(lat*100000.)/100000.;
        value.longitude=std::round(lon*100000.)/100000.;
        // Keep whole monthly totals, including February 2024. The number
        // of days over which they are distributed follows the simulation.
        for(int y=0;y<5;++y)
        {
            if(selectedYear && selectedYear!=2021+y) continue;
            for(int m=0;m<12;++m)
            {
                value.ghi[m]+=raw.ghi[y][m]/(selectedYear?1.:5.);
                value.dhi[m]+=raw.dhi[y][m]/(selectedYear?1.:5.);
            }
        }
        return value.valid()?value:LocalClimate{};
    }
};
}
