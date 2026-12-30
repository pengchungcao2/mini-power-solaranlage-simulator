// Standalone test: clang++ -std=c++20 EuropeMapTests.cpp
// The map of the location picker addresses the same one-degree stations as
// the coordinate fields. Check the cell arithmetic against the station
// table, the land table against the named cities, and the nearest-city note.
#include "../Source/Solarwerk/SolarClimate.h"
#include "../Source/Solarwerk/SolarEuropeMap.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace solarcity::europe;
namespace weather=solar::weather;
constexpr int presets=27;

// The rule of solarcity::Coordinates::grid, kept here so the test needs no
// engine header.
static int station(double lat,double lon)
{
    int col=0,row=0;
    return locate(lat,lon,col,row)?presets+index(col,row):-1;
}

int main()
{
    assert(presets+cells+9==weather::cityCount);
    // Every cell centre is the position of its own station.
    int landCells=0;
    for(int row=0;row<rows;++row)
        for(int col=0;col<columns;++col)
        {
            const int id=presets+index(col,row);
            assert(weather::latitudes[id]==latitude(row) && weather::longitudes[id]==longitude(col));
            assert(station(latitude(row),longitude(col))==id);
            int c=-1,r=-1;
            assert(locate(latitude(row),longitude(col),c,r) && c==col && r==row);
            // The text of the centre reads back as the same number.
            assert(std::stod(text(latitude(row)))==latitude(row));
            assert(std::stod(text(longitude(col)))==longitude(col));
            landCells+=isLand(col,row);
        }
    assert(text(50.5)=="50.5" && text(-1.5)=="-1.5" && text(-.5)=="-0.5" && text(.5)=="0.5");
    // Edges: north and west edges belong to the first cell, the outer east
    // and south edges to the last one; anything beyond is not on the map.
    int c=0,r=0;
    assert(locate(71.,-11.,c,r) && c==0 && r==0);
    assert(locate(34.,35.,c,r) && c==columns-1 && r==rows-1);
    assert(!locate(71.01,0.,c,r) && !locate(50.,35.01,c,r) && !locate(33.99,0.,c,r) && !locate(50.,-11.01,c,r));
    assert(locate(50.9,-.1,c,r) && longitude(c)==-.5 && latitude(r)==50.5);
    // Arrow keys stop at the edge.
    assert(stepColumn(0,-1)==0 && stepColumn(columns-1,1)==columns-1 && stepColumn(5,1)==6);
    assert(stepRow(0,-1)==0 && stepRow(rows-1,1)==rows-1 && stepRow(5,-1)==4);
    // Each named city on the map stands on a land cell and is its own
    // nearest city at distance zero.
    int onMap=0;
    for(int i=0;i<presets;++i)
    {
        double km=-1.;
        assert(nearest(weather::latitudes[i],weather::longitudes[i],weather::latitudes,weather::longitudes,presets,km)==i && km<1.e-6);
        if(!locate(weather::latitudes[i],weather::longitudes[i],c,r)) continue;
        ++onMap;
        if(!isLand(c,r)) std::printf("FAIL: %s lies on a sea cell (%d,%d)\n",weather::names[i],c,r);
        assert(isLand(c,r));
    }
    assert(onMap>=20);
    // Known places: land and sea, islands included.
    struct Place { const char* name; double lat,lon; bool land; };
    constexpr Place places[]={
        {"Mallorca",39.6,2.9,true},{"Malta",35.9,14.4,true},{"Kreta",35.2,24.9,true},{"Zypern",35.0,33.2,true},
        {"Sizilien",37.6,14.2,true},{"Island liegt westlich",64.9,-18.,false},{"Dublin",53.35,-6.26,true},
        {"Lissabon",38.72,-9.14,true},{"Tromsø",69.65,18.96,true},{"Helsinki",60.17,24.94,true},
        {"Athen",37.98,23.73,true},{"Biskaya",45.5,-5.5,false},{"Nordsee",56.5,3.5,false},
        {"Tyrrhenisches Meer",39.5,12.5,false},{"Schwarzes Meer",43.5,33.5,false},{"Nordatlantik",60.5,-9.5,false}};
    for(const auto& p:places)
    {
        const bool on=locate(p.lat,p.lon,c,r);
        const bool onLand=on && isLand(c,r);
        if(onLand!=p.land) std::printf("FAIL: %s\n",p.name);
        assert(onLand==p.land);
    }
    assert(landCells>900 && landCells<1300);
    // Distances: Munich to Berlin is about 504 km; a cell centre near Munich
    // names Munich as the nearest city.
    const double mb=distanceKm(weather::latitudes[0],weather::longitudes[0],weather::latitudes[1],weather::longitudes[1]);
    assert(mb>495. && mb<512.);
    double km=0.;
    assert(nearest(48.5,11.5,weather::latitudes,weather::longitudes,presets,km)==0 && km>30. && km<50.);
    assert(std::strcmp(weather::names[nearest(52.5,13.5,weather::latitudes,weather::longitudes,presets,km)],"Berlin")==0);
    std::printf("PASS: %d cells, %d land, %d of %d named cities on the map\n",cells,landCells,onMap,presets);
    return 0;
}
