#pragma once

#include "SolarLocalRadiation.h"
#include <algorithm>
#include <vector>

namespace solar::weather::local
{
// Native, north-first DWD pixels. Empty slots have latitude zero. Keep the
// rounded points with the tile so drawing and picking never need the file.
struct Tile
{
    int west=0,south=0;
    int firstCol=0,firstRow=0,width=0,height=0,count=0;
    struct Point { int lat=0,lon=0; };
    std::vector<Point> mask;

    int at(int col,int row) const
    {
        if(col<0 || row<0 || col>=width || row>=height) return -1;
        const auto i=std::size_t(row)*width+col;
        return i<mask.size() && mask[i].lat?(firstRow+row)*detail::columns+firstCol+col:-1;
    }
    bool contains(int cell) const
    {
        return cell>=0 && cell<detail::cells &&
               at(cell%detail::columns-firstCol,cell/detail::columns-firstRow)==cell;
    }
    bool position(int cell,double& lat,double& lon) const
    {
        if(!contains(cell)) return false;
        const int col=cell%detail::columns-firstCol,row=cell/detail::columns-firstRow;
        const auto& p=mask[std::size_t(row)*width+col];
        lat=p.lat/100000.;
        lon=p.lon/100000.;
        return true;
    }
};

namespace detail
{
// Invert the very same GK3 forward projection as lookup(). Approximate the
// local Jacobian by metres per degree rotated through grid convergence.
inline bool mapCentre(const unsigned char* shifts,int col,int row,double& lat,double& lon)
{
    constexpr double angleUnit=3.14159265358979323846/180.;
    const double east=3281000.+1000.*col,north=6103000.-1000.*row;
    lat=50.+(north-5540000.)/111250.;
    lon=9.+(east-3500000.)/(111320.*std::cos(lat*angleUnit));
    for(int pass=0;pass<5;++pass)
    {
        double x,y;
        project(lat,lon,x,y);
        const double dx=east-x,dy=north-y;
        if(std::abs(dx)+std::abs(dy)<.00001) break;
        const double convergence=std::sin(lat*angleUnit)*std::tan((lon-9.)*angleUnit);
        lon+=(dx+convergence*dy)/(111320.*std::cos(lat*angleUnit));
        lat+=(dy-convergence*dx)/111250.;
    }
    // Solve the inverse datum shift. The correction varies very slowly
    // over a pixel. Reuse the reader's interpolation and boundary checks.
    const double a=lat,b=lon;
    for(int pass=0;pass<2;++pass)
    {
        double shiftedLat=lat,shiftedLon=lon;
        if(!toDhdn(shifts,shiftedLat,shiftedLon)) return false;
        lat+=a-shiftedLat;
        lon+=b-shiftedLon;
    }
    return true;
}

// The geographic box is slightly rotated in the DWD projection. The corner
// envelope plus two guard cells bounds the scan. Only pixel centres that
// pass the exact geographic test below belong to this particular degree.
template<class Accept>
inline bool visitTile(const unsigned char* data,std::size_t size,int west,int south,Accept accept)
{
    if(west<5 || west>15 || south<47 || south>55 ||
       !data || size<recordsStart || std::memcmp(data,"MPDWD001",8)!=0 ||
       read32(data+8)!=columns || read32(data+12)!=rows || read32(data+16)!=2021 ||
       read32(data+20)!=5 || read32(data+24)!=stride) return false;
    const unsigned records=read32(data+28);
    if(!records || records>cells || size!=recordsStart+records*stride) return false;
    int left=columns,right=-1,top=rows,bottom=-1;
    for(int j=0;j<=1;++j) for(int i=0;i<=1;++i)
    {
        double east,north;
        project(south+j,west+i,east,north);
        const int col=int(std::floor((east-3280500.)/1000.));
        const int row=rows-1-int(std::floor((north-5237500.)/1000.));
        left=std::min(left,col-2); right=std::max(right,col+2);
        top=std::min(top,row-2); bottom=std::max(bottom,row+2);
    }
    for(int row=std::max(0,top);row<=std::min(bottom,rows-1);++row)
        for(int col=std::max(0,left);col<=std::min(right,columns-1);++col)
        {
            const int cell=row*columns+col;
            const unsigned id=read32(data+indexStart+4*cell);
            if(!id || id>records || read32(data+recordsStart+(id-1)*stride)!=unsigned(cell)) continue;
            double lat,lon;
            if(!mapCentre(data+header,col,row,lat,lon)) continue;
            if(lon>=west && lon<west+1 && lat>south && lat<=south+1 &&
               accept(col,row,lat,lon)) return true;
        }
    return false;
}
}

// For the overview stop at the first included pixel; never allocate a tile.
inline bool nearby(const unsigned char* data,std::size_t size,int west,int south)
{
    return detail::visitTile(data,size,west,south,[](int,int,double,double){ return true; });
}

inline Tile tile(const unsigned char* data,std::size_t size,int west,int south)
{
    Tile t;
    t.west=west;
    t.south=south;
    struct Pixel { int col,row; Tile::Point point; };
    std::vector<Pixel> selected;
    int left=detail::columns,right=-1,top=detail::rows,bottom=-1;
    detail::visitTile(data,size,west,south,[&](int col,int row,double lat,double lon)
    {
        // Keep edge cases in the owning 1° box even after five-place rounding.
        const int y=std::max(south*100000+1,int(std::round(lat*100000.)));
        const int x=std::min((west+1)*100000-1,int(std::round(lon*100000.)));
        selected.push_back({col,row,{y,x}});
        left=std::min(left,col); right=std::max(right,col);
        top=std::min(top,row); bottom=std::max(bottom,row);
        return false;
    });
    if(selected.empty()) return t;
    t.firstCol=left;
    t.firstRow=top;
    t.width=right-left+1;
    t.height=bottom-top+1;
    t.count=int(selected.size());
    t.mask.resize(std::size_t(t.width)*t.height);
    for(const auto& p:selected) t.mask[std::size_t(p.row-top)*t.width+(p.col-left)]=p.point;
    return t;
}
}
