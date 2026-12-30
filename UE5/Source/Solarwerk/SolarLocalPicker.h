#pragma once
#include "SolarCityUI.h"
#include "SolarLocalMap.h"

// UI geometry and hit tests use game units, not screen pixels. Leave room
// above and below for the geographic extent and keyboard instructions.
namespace solarcity
{
using LocalTile=solar::weather::local::Tile;
struct Landmark { const char* text; int cell; };
struct Detail
{
    LocalTile grid;
    std::vector<Landmark> places;
};
bool regionalDetail(int col,int row);
const Detail& detailFor(int col,int row);
constexpr Rect returnMap{806,535,266,48},zoomMap{1082,535,282,48};
constexpr Rect coarseMap{1082,535,282,48};
struct LocalFrame
{
    float x,y,step;
    const LocalTile& grid;
    explicit LocalFrame(const LocalTile& t):grid(t)
    {
        step=std::min({10.f,(mapArea.w-46.f)/std::max(1,t.width),(mapArea.h-90.f)/std::max(1,t.height)});
        x=mapArea.center()-.5f*step*t.width;
        y=mapArea.mid()-.5f*step*t.height;
    }
    int column(int cell) const { return cell%solar::weather::local::detail::columns-grid.firstCol; }
    int row(int cell) const { return cell/solar::weather::local::detail::columns-grid.firstRow; }
    float cx(int cell) const { return x+step*(column(cell)+.5f); }
    float cy(int cell) const { return y+step*(row(cell)+.5f); }
    int hit(float u,float v) const
    {
        if(u<x || v<y || u>=x+step*grid.width || v>=y+step*grid.height) return -1;
        return grid.at(int((u-x)/step),int((v-y)/step));
    }
    int next(int current,int dx,int dy) const
    {
        if(!grid.contains(current))
        {
            int best=-1,dist=1000000;
            for(int j=0;j<grid.height;++j) for(int i=0;i<grid.width;++i)
            {
                const int id=grid.at(i,j),a=2*i+1-grid.width,b=2*j+1-grid.height;
                if(id>=0 && a*a+b*b<dist) { best=id; dist=a*a+b*b; }
            }
            return best;
        }
        // Never skip an invalid cell, leave the 1° envelope or wrap at edges.
        return grid.at(column(current)+dx,row(current)+dy);
    }
    bool selectCell(Coordinates& target,int cell) const
    {
        double lat=0.,lon=0.;
        if(!grid.position(cell,lat,lon)) return false;
        auto proposed=target;
        proposed.values[0]=std::to_string(lat);
        proposed.values[1]=std::to_string(lon);
        proposed.match();
        proposed.follow();
        // Catch a projection, boundary or provider mismatch before changing
        // the cursor or the pending plan. Never silently commit a neighbour.
        if(proposed.col+europe::west!=grid.west || europe::north-proposed.row-1!=grid.south ||
           localData(proposed).cell!=cell) return false;
        proposed.detail=true;
        target=proposed;
        return true;
    }
};
inline bool openDetail(Coordinates& point)
{
    if(!regionalDetail(point.col,point.row)) return false;
    const auto& grid=detailFor(point.col,point.row).grid;
    if(!grid.count) return false;
    auto proposed=point;
    proposed.detail=true;
    proposed.regionalOnly=false;
    const LocalFrame frame(grid);
    if(!grid.contains(localData(proposed).cell) &&
       !frame.selectCell(proposed,frame.next(-1,0,0))) return false;
    point=proposed;
    return true;
}
}
