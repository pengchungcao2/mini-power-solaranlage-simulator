#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

// Europe on the one-degree weather grid, 11°W to 35°E and 34°N to 71°N.
// Each cell is one weather station of SolarClimate.h, so a cell picked on
// the map is stored like any other location. No engine types here: the
// standalone test Tests/EuropeMapTests.cpp includes this file directly.
namespace solarcity::europe
{
inline constexpr int west=-11,east=35,north=71,south=34;
inline constexpr int columns=east-west,rows=north-south,cells=columns*rows;

// Land cells, one row per degree from the north, bit 0 is the column that
// starts at 11°W. A cell counts as land when it holds any sizeable land, so
// coasts and the larger islands can be picked. The rows below are the same
// table as a picture (south label is the lower edge of the row):
//   70°N    #                          #############    
//   69°N                            ####################
//   68°N                          ######################
//   67°N                           #####################
//   66°N                         #######################
//   65°N                        ########################
//   64°N                       ############ ############
//   63°N                    ############################
//   62°N     ##           ##############  ##############
//   61°N      #          ##############   ##############
//   60°N           #     ###############################
//   59°N         ##       ##############   #############
//   58°N      ####        ##### #######    #############
//   57°N     #######         ######### #  ##############
//   56°N      #####          ### #####    ##############
//   55°N    ########         #######      ##############
//   54°N   ##########        ###### ####################
//   53°N   #### ######    ##############################
//   52°N  ##### #######  ###############################
//   51°N  ###  #########################################
//   50°N       #########################################
//   49°N           #####################################
//   48°N        ########################################
//   47°N        ########################################
//   46°N          ######################################
//   45°N           ################################# ###
//   44°N           ################################   ##
//   43°N   ##################  #### ##############      
//   42°N   ##############    ####### ############       
//   41°N    #############    ##  #####  ################
//   40°N    ##########       ##    #####################
//   39°N   ##########  ###   ##     ######### ##########
//   38°N   ############      #   #####   ###############
//   37°N    #########         ## ####    ###############
//   36°N      #####  ###########   ##     ##### ########
//   35°N      ###################  #        #####    ###
//   34°N      ##################                     ## 
inline constexpr std::uint64_t land[rows]={
    0x03ffe0000004ull, 0x3ffffc000000ull, 0x3fffff000000ull, 0x3ffffe000000ull,
    0x3fffff800000ull, 0x3fffffc00000ull, 0x3ffdffe00000ull, 0x3ffffffc0000ull,
    0x3fff3fff0018ull, 0x3fff1fff8010ull, 0x3fffffff8200ull, 0x3ffe3fff0180ull,
    0x3ffe1fdf00f0ull, 0x3fff2ff803f8ull, 0x3fff0fb801f0ull, 0x3fff03f803fcull,
    0x3ffffdf807feull, 0x3fffffff0fdeull, 0x3fffffff9fdfull, 0x3fffffffffe7ull,
    0x3fffffffffe0ull, 0x3ffffffffe00ull, 0x3fffffffffc0ull, 0x3fffffffffc0ull,
    0x3fffffffff00ull, 0x3bfffffffe00ull, 0x31fffffffe00ull, 0x00fffde7fffeull,
    0x007ffbf87ffeull, 0x3fffcf987ffcull, 0x3ffffe180ffcull, 0x3ff7fc18e7feull,
    0x3fff8f881ffeull, 0x3fff87b007fcull, 0x3fdf063ff9f0ull, 0x387c027ffff0ull,
    0x1800003ffff0ull};

constexpr bool inside(int col,int row) { return col>=0 && col<columns && row>=0 && row<rows; }
constexpr bool isLand(int col,int row) { return inside(col,row) && ((land[row]>>col)&1u)!=0; }
constexpr int index(int col,int row) { return row*columns+col; }
// Centre of a cell.
constexpr double latitude(int row) { return north-row-.5; }
constexpr double longitude(int col) { return west+col+.5; }
// Cell that contains a point, by the rule of Coordinates::grid: the west and
// north edges belong to the cell, the outer east and south edges too.
inline bool locate(double lat,double lon,int& col,int& row)
{
    if(lon<west || lon>east || lat<south || lat>north) return false;
    col=std::min(columns-1,int(std::floor(lon))-west);
    row=std::min(rows-1,north-int(std::ceil(lat)));
    return true;
}
// One arrow-key step. The cursor stops at the edge of the map.
constexpr int stepColumn(int col,int by) { return col+by<0?0:col+by>=columns?columns-1:col+by; }
constexpr int stepRow(int row,int by) { return row+by<0?0:row+by>=rows?rows-1:row+by; }
// The text a coordinate field holds for a cell centre: "50.5", "-1.5".
inline std::string text(double centre)
{
    const int twice=int(std::lround(centre*2.));
    return std::string(twice<0?"-":"")+std::to_string((twice<0?-twice:twice)/2)+".5";
}
// Great-circle distance in km.
inline double distanceKm(double lat1,double lon1,double lat2,double lon2)
{
    constexpr double degree=3.14159265358979323846/180.,earthKm=6371.0088;
    const double a=std::sin((lat1-lat2)*degree*.5),b=std::sin((lon1-lon2)*degree*.5);
    const double h=a*a+std::cos(lat1*degree)*std::cos(lat2*degree)*b*b;
    return 2.*earthKm*std::asin(std::sqrt(std::clamp(h,0.,1.)));
}
// Nearest of the first `count` stations, the named cities of the catalogue.
template<class Latitudes,class Longitudes>
int nearest(double lat,double lon,const Latitudes& lats,const Longitudes& lons,int count,double& km)
{
    int best=-1;
    km=0.;
    for(int i=0;i<count;++i)
    {
        const double d=distanceKm(lat,lon,lats[i],lons[i]);
        if(best<0 || d<km) { best=i; km=d; }
    }
    return best;
}
static_assert(columns==46 && rows==37 && columns<=64);
static_assert(isLand(22,22) && isLand(24,18) && !isLand(0,36) && !isLand(5,26));
}
