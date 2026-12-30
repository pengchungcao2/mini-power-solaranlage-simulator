#pragma once

#ifndef SOLAR_CITY_HEADLESS
#include "SolarFront.h"
#endif
#include "SolarClimate.h"
#include "SolarLocalClimate.h"
#include "SolarEuropeMap.h"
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
// Map view: the one-degree grid of SolarEuropeMap.h on the left, the two
// coordinate fields and the matched weather location on the right.
constexpr Rect address{805,99,566,37},maps{807,128,320,55},paste{1138,128,233,55};
constexpr Rect yearButton(bool map,bool next)
{
    return map?Rect{next?1308.f:806.f,413,56,48}:Rect{next?673.f:76.f,516,58,50};
}
constexpr Rect mapSwitch{748,27,128,50};
constexpr Rect mapArea{60,114,690,629},mapCard{782,106,606,643},mapApply{806,672,558,58};
constexpr float mapCellW=mapArea.w/europe::columns,mapCellH=mapArea.h/europe::rows;
constexpr Rect mapCell(int col,int row) { return {mapArea.x+col*mapCellW,mapArea.y+row*mapCellH,mapCellW,mapCellH}; }
constexpr Rect mapInput(int axis) { return {806.f+283.f*axis,190,275,56}; }
// Cell under a pointer in frame units.
inline bool mapAt(float x,float y,int& col,int& row)
{
    if(x<mapArea.x || y<mapArea.y || x>=mapArea.x+mapArea.w || y>=mapArea.y+mapArea.h) return false;
    col=std::min(europe::columns-1,int((x-mapArea.x)/mapCellW));
    row=std::min(europe::rows-1,int((y-mapArea.y)/mapCellH));
    return true;
}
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
static_assert(mapSwitch.x+mapSwitch.w<toggle.x && mapArea.x+mapArea.w<mapCard.x && mapArea.y+mapArea.h<756.f &&
              mapInput(1).x+mapInput(1).w<=mapApply.x+mapApply.w && mapApply.y+mapApply.h<mapCard.y+mapCard.h);

// Decimal parsing is
// locale independent and permits both keyboard separators, including numpad.
struct Coordinates
{
    bool entering=false,outside=false;
    // Map view and its cursor cell. No cell while the typed position lies
    // outside the grid or is incomplete.
    bool map=false,detail=false,regionalOnly=false;
    int col=-1,row=-1;
    int field=0,station=-1,year=0;
    bool pasteError=false;
    void changeYear(int delta)
    {
        const int n=year?year-2020:0;
        const int slot=(n+6+delta)%6;
        year=slot?2020+slot:0;
    }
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
    static_assert(west==europe::west && east==europe::east && north==europe::north && south==europe::south);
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
        pasteError=false;
        regionalOnly=false;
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
    // Accept a single copied location. Never consume a URL, an address or
    // extra fields, and leave the previous pair untouched on invalid paste.
    bool pastePair(std::string text)
    {
        pasteError=true;
        if(text.empty() || text.size()>96) return false;
        const auto blank=" \r\n\t";
        auto trim=[&](std::string value)
        {
            const auto first=value.find_first_not_of(blank);
            if(first==std::string::npos) return std::string{};
            return value.substr(first,value.find_last_not_of(blank)-first+1);
        };
        text=trim(text);
        auto sep=text.find(';');
        if(sep==std::string::npos)
        {
            if(std::count(text.begin(),text.end(),',')==1) sep=text.find(',');
            else sep=text.find_first_of(blank);
        }
        if(sep==std::string::npos) return false;
        std::string pair[]={trim(text.substr(0,sep)),trim(text.substr(sep+1))};
        for(int i=0;i<2;++i)
        {
            std::replace(pair[i].begin(),pair[i].end(),',','.');
            double x=0.;
            if(pair[i].size()>20 || !read(pair[i],i?180.:90.,x)) return false;
        }
        values[0]=pair[0]; values[1]=pair[1]; field=1;
        match();
        if(map) follow();
        return true;
    }
    void reopen(const solar::weather::LocalClimate& local)
    {
        *this={};
        if(!local.valid()) return;
        entering=true;
        year=local.year;
        values[0]=std::to_string(local.latitude);
        values[1]=std::to_string(local.longitude);
        match();
    }
    int coarseStation() const
    {
        double lat=0.,lon=0.;
        if(station<0 || !read(values[0],90.,lat) || !read(values[1],180.,lon)) return -1;
        const int area=regional(lat,lon);
        return area>=0 && area<solar::weather::cityCount?area:station;
    }
    double coarseDistance() const
    {
        const int area=coarseStation();
        if(area<0 || area==station) return distance;
        double lat=0.,lon=0.;
        if(!read(values[0],90.,lat) || !read(values[1],180.,lon)) return 0.;
        constexpr double degree=3.14159265358979323846/180.;
        const double site=solar::weather::latitudes[area];
        const double x=std::sin((lat-site)*degree*.5),y=std::sin((lon-solar::weather::longitudes[area])*degree*.5);
        const double h=x*x+std::cos(lat*degree)*std::cos(site*degree)*y*y;
        return 2.*6371.0088*std::asin(std::sqrt(std::clamp(h,0.,1.)));
    }
    // Move the map cursor to the typed position.
    void follow()
    {
        double lat=0.,lon=0.;
        if(!read(values[0],90.,lat) || !read(values[1],180.,lon) || !europe::locate(lat,lon,col,row)) col=row=-1;
    }
    // Put the cursor on a cell and take its centre into both fields.
    void pick(int c,int r)
    {
        if(!europe::inside(c,r)) return;
        values[0]=europe::text(europe::latitude(r));
        values[1]=europe::text(europe::longitude(c));
        match();
        detail=false;
        col=c; row=r;
    }
    // Open the map on the typed position, otherwise on the given location.
    void openMap(int current)
    {
        map=true;
        entering=false;
        double lat=0.,lon=0.;
        // A complete typed position stays, also beyond the map.
        if(read(values[0],90.,lat) && read(values[1],180.,lon)) { follow(); return; }
        const int at=current>=0 && current<solar::weather::cityCount?current:0;
        int c=0,r=0;
        if(!europe::locate(solar::weather::latitudes[at],solar::weather::longitudes[at],c,r))
            europe::locate(solar::weather::latitudes[0],solar::weather::longitudes[0],c,r);
        pick(c,r);
    }
    // Arrow keys. Without a cursor the first step starts in the middle.
    void step(int dx,int dy)
    {
        if(col<0) pick(europe::columns/2,europe::rows/2);
        else pick(europe::stepColumn(col,dx),europe::stepRow(row,dy));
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
        if(map) follow();
    }
};
FString name(int location);
FString place(int location,const solar::weather::LocalClimate& local);
solar::weather::LocalClimate localData(const Coordinates& coords);
}
