#include "../Source/Solarwerk/SolarLocalMap.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <limits>
#include <vector>

using namespace solar::weather::local;

#define REQUIRE(test) do { if(!(test)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#test); return 1; } } while(false)

int main(int argc,char** argv)
{
    Tile empty=tile(nullptr,0,13,52);
    double lat=0.,lon=0.;
    REQUIRE(!empty.count && !empty.contains(0) && !empty.position(0,lat,lon));
    REQUIRE(!nearby(nullptr,0,13,52) && empty.at(0,0)==-1);
    if(argc==1)
    {
        std::puts("PASS: empty map. Pass Germany-2021-25.dwd to verify every cell.");
        return 0;
    }
    std::ifstream input(argv[1],std::ios::binary|std::ios::ate);
    const auto length=static_cast<std::streamoff>(input.tellg());
    REQUIRE(input && length>0 && length<100000000);
    std::vector<unsigned char> data(static_cast<std::size_t>(length));
    REQUIRE(input.seekg(0).read(reinterpret_cast<char*>(data.data()),length));
    const auto* p=data.data();
    const auto size=data.size();
    REQUIRE(!tile(p,size-1,13,52).count && !nearby(p,detail::header,13,52));
    REQUIRE(!tile(p,size,0,51).count && !nearby(p,size,16,48));
    REQUIRE(!tile(p,size,std::numeric_limits<int>::max(),52).count);
    REQUIRE(!tile(p,size,13,std::numeric_limits<int>::min()).count);
    auto berlin=tile(p,size,13,52);
    REQUIRE(berlin.contains(179060) && berlin.position(179060,lat,lon));
    REQUIRE(std::abs(lat-52.52094)<1.e-8 && std::abs(lon-13.40503)<1.e-8);
    REQUIRE(berlin.at(518-berlin.firstCol,273-berlin.firstRow)==179060);
    REQUIRE(!berlin.contains(366425) && !berlin.position(366425,lat,lon));
    REQUIRE(!tile(p,size,8,50).contains(484*detail::columns+170)); // rejected DHI > GHI
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    int nearbyCount=0;
    for(int s=34;s<71;++s) for(int w=-11;w<35;++w)
        nearbyCount+=int(nearby(p,size,w,s));
    const auto overview=Clock::now();
    int included=0,tiles=0;
    std::vector<unsigned char> visited(detail::cells);
    for(int s=47;s<=55;++s) for(int w=5;w<=15;++w)
    {
        const auto t=tile(p,size,w,s);
        REQUIRE(t.west==w && t.south==s);
        REQUIRE((t.count>0)==nearby(p,size,w,s));
        REQUIRE(t.at(-1,0)==-1 && t.at(0,-1)==-1 && t.at(t.width,0)==-1 && t.at(0,t.height)==-1);
        REQUIRE(!t.contains(-1) && !t.contains(detail::cells));
        int found=0;
        for(int r=0;r<t.height;++r) for(int c=0;c<t.width;++c)
        {
            const int cell=t.at(c,r);
            const int expected=(r+t.firstRow)*detail::columns+c+t.firstCol;
            if(cell<0)
            {
                REQUIRE(!t.contains(expected));
                continue;
            }
            REQUIRE(cell==expected && t.contains(cell) && !visited[cell]);
            REQUIRE(t.position(cell,lat,lon));
            REQUIRE(lat>s && lat<=s+1 && lon>=w && lon<w+1);
            REQUIRE(std::abs(std::round(lat*100000.)-lat*100000.)<1.e-7);
            REQUIRE(std::abs(std::round(lon*100000.)-lon*100000.)<1.e-7);
            Radiation series;
            REQUIRE(lookup(p,size,lat,lon,series) && series.cell==cell);
            visited[cell]=1;
            ++found;
        }
        REQUIRE(found==t.count);
        included+=found;
        tiles+=int(found>0);
    }
    REQUIRE(tiles==nearbyCount);
    for(int i=0;i<detail::cells;++i)
        REQUIRE(bool(visited[i])==(detail::read32(p+detail::indexStart+4*i)!=0));
    REQUIRE(unsigned(included)==detail::read32(p+28));
    const auto finish=Clock::now();
    std::printf("PASS: %d tiles, %d distinct DWD cells, all round trips. Overview %.2f ms; exhaustive check %.2f ms.\n",
        tiles,included,std::chrono::duration<double,std::milli>(overview-start).count(),
        std::chrono::duration<double,std::milli>(finish-overview).count());
    return 0;
}
