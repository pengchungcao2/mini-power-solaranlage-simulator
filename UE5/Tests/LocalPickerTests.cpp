// Standalone test of the actual coordinate parser, detail transitions and
// hit geometry. Only Unreal drawing types and the file provider are replaced.
#define SOLAR_CITY_HEADLESS
class FString;
namespace solarfront
{
struct Rect
{
    float x,y,w,h;
    float center() const { return x+w*.5f; }
    float mid() const { return y+h*.5f; }
};
}
#include "../Source/Solarwerk/SolarLocalPicker.h"
#include <cstdio>
#include <fstream>
#include <vector>

namespace
{
std::vector<unsigned char> bytes;
enum class Fault { None, Missing, WrongCell };
Fault fault=Fault::None;

bool unchanged(const solarcity::Coordinates& a,const solarcity::Coordinates& b)
{
    return a.entering==b.entering && a.outside==b.outside && a.map==b.map &&
        a.detail==b.detail && a.regionalOnly==b.regionalOnly && a.col==b.col && a.row==b.row &&
        a.field==b.field && a.station==b.station && a.year==b.year && a.pasteError==b.pasteError &&
        a.values[0]==b.values[0] && a.values[1]==b.values[1] && a.distance==b.distance;
}
}

namespace solarcity
{
// Same preconditions, rounding and real data lookup as SolarLocalData.cpp.
solar::weather::LocalClimate localData(const Coordinates& coords)
{
    if(coords.station<0 || coords.pasteError || coords.regionalOnly || fault==Fault::Missing) return {};
    double lat=0.,lon=0.;
    if(!Coordinates::read(coords.values[0],90.,lat) || !Coordinates::read(coords.values[1],180.,lon) ||
       lat<47. || lat>56. || lon<5. || lon>16.) return {};
    lat=std::round(lat*100000.)/100000.;
    lon=std::round(lon*100000.)/100000.;
    solar::weather::local::Radiation data;
    if(!solar::weather::local::lookup(bytes.data(),bytes.size(),lat,lon,data)) return {};
    if(fault==Fault::WrongCell) ++data.cell;
    return solar::weather::LocalClimate::from(data,coords.station,lat,lon,coords.year);
}

bool regionalDetail(int col,int row)
{
    return europe::inside(col,row) &&
        solar::weather::local::nearby(bytes.data(),bytes.size(),europe::west+col,europe::north-row-1);
}

const Detail& detailFor(int col,int row)
{
    static Detail cached;
    const int west=europe::west+col,south=europe::north-row-1;
    if(cached.grid.west!=west || cached.grid.south!=south)
        cached.grid=solar::weather::local::tile(bytes.data(),bytes.size(),west,south);
    return cached;
}
}

#define REQUIRE(test) do { if(!(test)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#test); return 1; } } while(false)

int main(int argc,char** argv)
{
    using namespace solarcity;
    Coordinates a,b;
    a.map=b.map=true;
    REQUIRE(a.pastePair("52.52000, 13.40500") && b.pastePair(" 52,53500; 13,40500 "));
    REQUIRE(a.station>=0 && a.station==b.station && a.coarseStation()==b.coarseStation());
    REQUIRE(a.col==b.col && a.row==b.row);
    const auto parsed=a;
    REQUIRE(!a.pastePair("https://example.org/52.52,13.405") && a.pasteError);
    REQUIRE(a.values[0]==parsed.values[0] && a.values[1]==parsed.values[1] && a.station==parsed.station);
    REQUIRE(!a.pastePair("91, 13") && !a.pastePair("52.52,13.405,12"));
    REQUIRE(a.pastePair("52.52000 13.40500") && !a.pasteError);
    const auto noFile=a;
    REQUIRE(!openDetail(a) && unchanged(a,noFile));
    if(argc==1)
    {
        std::puts("PASS: coordinate entry and unavailable file. Supply Germany-2021-25.dwd for picker tests.");
        return 0;
    }
    std::ifstream inputFile(argv[1],std::ios::binary|std::ios::ate);
    const auto length=static_cast<std::streamoff>(inputFile.tellg());
    REQUIRE(inputFile && length>0 && length<100000000);
    bytes.resize(static_cast<std::size_t>(length));
    REQUIRE(inputFile.seekg(0).read(reinterpret_cast<char*>(bytes.data()),length));

    Coordinates paris;
    paris.map=true;
    REQUIRE(paris.pastePair("48.8566, 2.3522") && paris.station>=0);
    const auto oldParis=paris;
    REQUIRE(!regionalDetail(paris.col,paris.row) && !openDetail(paris) && unchanged(paris,oldParis));

    const auto one=localData(a),two=localData(b);
    REQUIRE(one.valid() && two.valid() && one.cell==179060 && one.cell!=two.cell);
    REQUIRE(one.source==two.source && one!=two);
    a.year=2025;
    a.regionalOnly=true;
    REQUIRE(!localData(a).valid());
    REQUIRE(openDetail(a) && a.detail && !a.regionalOnly && a.year==2025);
    REQUIRE(localData(a).cell==one.cell && localData(a).year==2025);
    const auto& grid=detailFor(a.col,a.row).grid;
    const LocalFrame frame(grid);
    REQUIRE(grid.contains(one.cell) && grid.contains(two.cell) && grid.contains(frame.next(-1,0,0)));
    REQUIRE(frame.hit(frame.x-1.f,frame.y)==-1 && frame.hit(frame.x,frame.y-1.f)==-1);
    REQUIRE(frame.hit(frame.x+frame.step*grid.width,frame.y)==-1);
    REQUIRE(frame.hit(frame.x,frame.y+frame.step*grid.height)==-1);
    const int clicked=frame.hit(frame.cx(two.cell),frame.cy(two.cell));
    REQUIRE(clicked==two.cell && frame.selectCell(a,clicked) && localData(a).cell==two.cell);
    REQUIRE(a.detail && a.year==2025 && !a.regionalOnly);
    Coordinates reopened;
    reopened.reopen(localData(a));
    REQUIRE(localData(reopened)==localData(a));

    const int right=frame.next(clicked,1,0),north=frame.next(clicked,0,-1);
    REQUIRE(right==clicked+1 && north==clicked-solar::weather::local::detail::columns);
    REQUIRE(frame.next(right,-1,0)==clicked && frame.next(north,0,1)==clicked);
    REQUIRE(frame.selectCell(a,right) && localData(a).cell==right);
    REQUIRE(frame.selectCell(a,north) && localData(a).cell==north);

    int holes=0,stops=0;
    for(int r=0;r<grid.height;++r) for(int c=0;c<grid.width;++c)
    {
        const int idHere=grid.at(c,r);
        REQUIRE(frame.hit(frame.x+(c+.5f)*frame.step,frame.y+(r+.5f)*frame.step)==idHere);
        if(idHere<0) { ++holes; continue; }
        REQUIRE(frame.next(idHere,1,0)==grid.at(c+1,r));
        REQUIRE(frame.next(idHere,0,-1)==grid.at(c,r-1));
        if(frame.next(idHere,1,0)<0) ++stops;
    }
    REQUIRE(holes>0 && stops>0);
    const auto previous=a;
    REQUIRE(!frame.selectCell(a,-1) && !frame.selectCell(a,366425) && unchanged(a,previous));
    for(auto error:{Fault::Missing,Fault::WrongCell})
    {
        fault=error;
        REQUIRE(!frame.selectCell(a,clicked) && unchanged(a,previous));
    }
    fault=Fault::Missing;
    auto pending=parsed;
    pending.regionalOnly=true;
    const auto before=pending;
    REQUIRE(!openDetail(pending) && unchanged(pending,before));
    fault=Fault::None;
    REQUIRE(openDetail(pending) && localData(pending).cell==one.cell);

    // DWD rejected this pixel (DHI exceeds GHI in January 2021). The degree
    // still has usable neighbours, so opening it selects a valid start point.
    Coordinates gap;
    gap.map=true;
    REQUIRE(gap.pastePair("50.70448, 8.30531") && !localData(gap).valid());
    REQUIRE(openDetail(gap) && gap.detail && localData(gap).valid());
    const LocalFrame gapFrame(detailFor(gap.col,gap.row).grid);
    const int missing=484*solar::weather::local::detail::columns+170;
    const auto beforeGap=gap;
    REQUIRE(gapFrame.hit(gapFrame.cx(missing),gapFrame.cy(missing))==-1);
    REQUIRE(!gapFrame.selectCell(gap,missing) && unchanged(gap,beforeGap));
    std::printf("PASS: station %d, Berlin cells %d/%d, %d map holes, %d arrow stops, Paris, paste and rejection.\n",
                one.source,one.cell,two.cell,holes,stops);
    return 0;
}
