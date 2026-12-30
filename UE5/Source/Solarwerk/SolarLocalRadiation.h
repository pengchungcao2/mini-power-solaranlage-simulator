#pragma once

#include <cmath>
#include <cstddef>
#include <cstring>

// Offline DWD CDC grids V003, 2021–2025 (CC BY 4.0).
// Data provenance, file layout and reproducible export in Tools/BuildLocalRadiation.py.
namespace solar::weather::local
{
struct Radiation
{
    double ghi[5][12]{}, dhi[5][12]{}; // actual calendar-month sums, kWh/m²
    int cell=-1;                      // original DWD row-major raster, north first
};

namespace detail
{
inline constexpr int columns=654, rows=866, cells=columns*rows;
inline constexpr int nodesX=62, nodesY=84;
inline constexpr std::size_t header=32, indexStart=header+nodesX*nodesY*8,
                             recordsStart=indexStart+cells*4, stride=244;

inline unsigned read16(const unsigned char* p)
{
    return unsigned(p[0]) | (unsigned(p[1])<<8);
}
inline unsigned read32(const unsigned char* p)
{
    return read16(p) | (read16(p+2)<<16);
}

// Invert AdV BeTA2007 (DHDN to ETRS89, EPSG:15949 with WGS84 as ETRS89).
// The NTv2 geographic axes run northward and westward, in seconds of arc.
inline bool toDhdn(const unsigned char* shifts,double& lat,double& lon)
{
    const double north=lat*3600., west=-lon*3600.;
    double a=north,b=west;
    for(int pass=0;pass<4;++pass)
    {
        const double x=(b+56400.)/600.,y=(a-169200.)/360.;
        if(!(x>=0. && x<nodesX-1 && y>=0. && y<nodesY-1)) return false;
        const int col=int(x),row=int(y);
        double da=0.,db=0.;
        for(int j=0;j<2;++j) for(int i=0;i<2;++i)
        {
            const auto* node=shifts+8*((row+j)*nodesX+col+i);
            const double w=(i?x-col:1.-(x-col))*(j?y-row:1.-(y-row));
            const unsigned dy=read32(node),dx=read32(node+4);
            if(dy>64000000 || dx>64000000) return false;
            da+=w*(double(dy)-32000000.)*1.e-6;
            db+=w*(double(dx)-32000000.)*1.e-6;
        }
        a=north-da;
        b=west-db;
    }
    lat=a/3600.;
    lon=-b/3600.;
    return true;
}

// DWD help/gk3.prj, Bessel 1841 transverse Mercator, zone 3 (EPSG:31467).
inline void project(double lat,double lon,double& east,double& north)
{
    constexpr double radiansPerDegree=3.14159265358979323846/180., a=6377397.155;
    constexpr double f=1./299.1528128,e=f*(2.-f),ep=e/(1.-e),e2=e*e,e3=e2*e;
    const double p=lat*radiansPerDegree, cs=std::cos(p),s=std::sin(p),tn=std::tan(p);
    const double n=a/std::sqrt(1.-e*s*s),t=tn*tn,c=ep*cs*cs;
    const double u=(lon-9.)*radiansPerDegree*cs,u2=u*u;
    const double m=a*((1.-e/4.-3.*e2/64.-5.*e3/256.)*p
        -(3.*e/8.+3.*e2/32.+45.*e3/1024.)*std::sin(2.*p)
        +(15.*e2/256.+45.*e3/1024.)*std::sin(4.*p)-35.*e3*std::sin(6.*p)/3072.);
    east=3500000.+n*u*(1.+u2*((1.-t+c)/6.+u2*(5.-18.*t+t*t+72.*c-58.*ep)/120.));
    north=m+n*tn*u2*(.5+u2*((5.-t+9.*c+4.*c*c)/24.
          +u2*(61.-58.*t+t*t+600.*c-330.*ep)/720.));
}

inline int rasterCell(double east,double north)
{
    // ESRI ASCII XLLCORNER/YLLCORNER are outer edges, not cell centres.
    const double x=(east-3280500.)/1000.,y=(north-5237500.)/1000.;
    if(!(x>=0. && x<columns && y>=0. && y<rows)) return -1;
    return (rows-1-int(y))*columns+int(x);
}
}

// A missing file, unavailable cell or invalid pair rejects the entire series.
// Never borrow another cell. The caller retains its usual fallback on failure.
inline bool lookup(const unsigned char* data,std::size_t size,double latitude,double longitude,Radiation& out)
{
    using namespace detail;
    out=Radiation{};
    if(!data || size<recordsStart || std::memcmp(data,"MPDWD001",8)!=0 ||
       read32(data+8)!=columns || read32(data+12)!=rows || read32(data+16)!=2021 ||
       read32(data+20)!=5 || read32(data+24)!=stride) return false;
    const unsigned count=read32(data+28);
    if(!count || count>cells || size!=recordsStart+count*stride) return false;
    if(!toDhdn(data+header,latitude,longitude)) return false;
    double east,north;
    project(latitude,longitude,east,north);
    const int cell=rasterCell(east,north);
    if(cell<0) return false;
    const unsigned id=read32(data+indexStart+4*cell);
    if(id==0 || id>count) return false;
    const auto* rec=data+recordsStart+(id-1)*stride;
    if(read32(rec)!=unsigned(cell)) return false;
    Radiation result;
    result.cell=cell;
    for(int y=0;y<5;++y) for(int m=0;m<12;++m)
    {
        const auto* v=rec+4+4*(12*y+m);
        const unsigned g=read16(v),d=read16(v+2);
        if(!d || d>g || g>35000) return false;
        result.ghi[y][m]=g*.01;
        result.dhi[y][m]=d*.01;
    }
    out=result;
    return true;
}
}
