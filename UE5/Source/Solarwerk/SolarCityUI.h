#pragma once

#include "SolarFront.h"
#include "SolarClimate.h"
#include <algorithm>
#include <cmath>
#include <string>

// Two views of the same stable location IDs. The three German cities in the
// European ranking deliberately point to the same observations and save IDs.
namespace solarcity
{
using solarfront::Rect;
constexpr int german=10, european=int(sizeof(solar::weather::european)/sizeof(int));
constexpr int total=german+european,columns=5,presets=27;
constexpr Rect equipment{323,36,195,46},cancel{1171,27,217,50};
constexpr Rect toggle{886,27,268,50},apply{76,633,655,62};
constexpr Rect input(int axis) { return {76,200.f+127*axis,655,61}; }
constexpr Rect key(int i) { return {807.f+192.f*(i%3),200.f+99.f*(i/3),180,86}; }
constexpr Rect erase{807,596,276,83},clear{1095,596,276,83};
constexpr char keys[]="123456789-0.";
constexpr Rect tile(int slot)
{
    return {52.f+269.f*(slot%columns),140.f+90.f*(slot/columns)+(slot>=german?67.f:0.f),259,80};
}
constexpr int id(int slot)
{
    return slot<0 || slot>=total?-1:slot<german?slot:solar::weather::european[slot-german];
}
constexpr int first(int location)
{
    for(int s=0;s<total;++s) if(id(s)==location) return s;
    return 0;
}
constexpr int move(int slot,int dx,int dy)
{
    return ((slot/columns+dy+total/columns)%(total/columns))*columns+
           (slot%columns+dx+columns)%columns;
}
constexpr bool coversCatalogue()
{
    for(int i=0;i<presets;++i) if(id(first(i))!=i) return false;
    for(int i=german;i<total;++i)
    {
        if(id(i)<0 || id(i)>=presets) return false;
        for(int j=german;j<i;++j) if(id(i)==id(j)) return false;
    }
    return true;
}
static_assert(european==20 && solar::weather::cityCount>=presets && coversCatalogue() && tile(total-1).y+tile(total-1).h<=740.f);
static_assert(input(0).x+input(0).w<key(0).x && key(11).y+key(11).h<erase.y && clear.x+clear.w<1440);

// Keep only the matched weather ID when the picker closes. Decimal parsing is
// locale independent and permits both keyboard separators, including numpad.
struct Coordinates
{
    bool entering=false,outside=false;
    int field=0,station=-1;
    std::string values[2];
    double distance=0.;
    static bool read(const std::string& value,double limit,double& number)
    {
        const bool negative=!value.empty() && value.front()=='-';
        bool digit=false,fraction=false;
        double divisor=1.;
        number=0.;
        for(size_t i=negative?1:0;i<value.size();++i)
        {
            const char c=value[i];
            if(c=='.' && !fraction) {fraction=true; continue;}
            if(c<'0' || c>'9') return false;
            digit=true;
            number=number*10.+(c-'0');
            if(fraction) divisor*=10.;
        }
        // Divide once so typing a decimal boundary compares exactly as the
        // corresponding decimal literal in a region's inclusive bounds.
        number/=divisor;
        if(!digit || number>limit) return false;
        if(negative) number=-number;
        return true;
    }
    // West/north inclusive tiles with the outer east/south boundary included.
    // Using the containing cell avoids crossing a row at high latitudes when
    // another centre happens to be closer on the sphere.
    static constexpr int west=-11,east=35,north=71,south=34;
    static constexpr int gridColumns=east-west,gridRows=north-south,regionStart=presets+gridColumns*gridRows;
    static int grid(double lat,double lon)
    {
        if(lon<west || lon>east || lat<south || lat>north) return -1;
        // Round before shifting by the origin to preserve points just west
        // of a longitude boundary, including the zero meridian.
        const int col=std::min(gridColumns-1,int(std::floor(lon))-west);
        const int row=std::min(gridRows-1,north-int(std::ceil(lat)));
        return presets+row*gridColumns+col;
    }
    // Outer regions follow the regular grid in the generated station table.
    // Use their supplied rectangles only beyond the continental grid.
    static int regional(double lat,double lon)
    {
        const int cell=grid(lat,lon);
        if(cell>=0) return cell;
        int index=regionStart;
        for(const auto& box:solar::weather::outer)
        {
            if(index>=solar::weather::cityCount) break;
            if(lat>=box[0] && lat<=box[1] && lon>=box[2] && lon<=box[3]) return index;
            ++index;
        }
        return -1;
    }
    void match()
    {
        station=-1;
        outside=false;
        distance=0.;
        double lat=0.,lon=0.;
        if(!read(values[0],90.,lat) || !read(values[1],180.,lon)) return;
        constexpr double degree=3.14159265358979323846/180.;
        constexpr double earthKm=6371.0088;
        auto haversine=[&](int i)
        {
            const double site=solar::weather::latitudes[i];
            const double a=std::sin((lat-site)*degree*.5);
            const double b=std::sin((lon-solar::weather::longitudes[i])*degree*.5);
            const double h=a*a+std::cos(lat*degree)*std::cos(site*degree)*b*b;
            return h;
        };
        double closest=2.;
        for(int i=0;i<presets;++i)
        {
            const double h=haversine(i);
            if(h<closest) { closest=h; station=i; }
        }
        const double radius=std::sin(5./(2.*earthKm));
        if(closest>radius*radius)
        {
            const int cell=regional(lat,lon);
            if(cell<0) { outside=true; station=-1; return; }
            if(cell<solar::weather::cityCount) { station=cell; closest=haversine(cell); }
        }
        distance=2.*earthKm*std::asin(std::sqrt(std::clamp(closest,0.,1.)));
    }
    void type(char c)
    {
        auto& value=values[field];
        if(c=='\b') { if(!value.empty()) value.pop_back(); }
        else if(c=='x') value.clear();
        else if(c=='-')
        {
            if(!value.empty() && value.front()=='-') value.erase(0,1);
            else value.insert(value.begin(),'-');
        }
        else if(c=='.' || c==',')
        {
            if(value.find('.')!=std::string::npos) return;
            if(value.empty() || value=="-") value+='0';
            value+='.';
        }
        else if(c>='0' && c<='9' && value.size()<14) value+=c;
        else return;
        match();
    }
};
FString name(int location);
}
