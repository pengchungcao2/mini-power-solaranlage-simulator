#include "../Source/Solarwerk/SolarLocalRadiation.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <vector>

using namespace solar::weather::local;

static void boundaries()
{
    using namespace detail;
    // The lower left corner belongs to the last row. The top and right edges are outside.
    assert(rasterCell(3280500.,5237500.)==(rows-1)*columns);
    assert(rasterCell(3281499.99,5238499.99)==(rows-1)*columns);
    assert(rasterCell(3281500.,5238500.)==(rows-2)*columns+1);
    assert(rasterCell(3281000.,6103000.)==0);
    assert(rasterCell(3934499.99,6103499.99)==columns-1);
    assert(rasterCell(3280499.99,5238000.)==-1 && rasterCell(3281000.,5237499.99)==-1);
    assert(rasterCell(3934500.,5238000.)==-1 && rasterCell(3281000.,6103500.)==-1);
    Radiation out;
    out.cell=42;
    out.ghi[0][0]=42.;
    assert(!lookup(nullptr,0,52.52,13.405,out));
    assert(out.cell==-1 && out.ghi[0][0]==0.);
}

static void verifyGrid(std::vector<unsigned char>& file)
{
    using namespace detail;
    auto* p=file.data();
    const auto size=file.size();
    Radiation out;
    auto at=[&](double lat,double lon){return lookup(p,size,lat,lon,out);};
    assert(at(52.52,13.405) && out.cell==179060);

    // Independent BKG control points 1, 2, 9 and 31, ETRS89 to DE_DHDN_3GK3.
    // https://crs.bkg.bund.de/crs/descrtrans/BeTA/BETA2007testdaten.csv
    const double points[][4]={
        {53.498461143331,7.482506019176,3399371.190396,5930724.531323},
        {52.498573633365,10.465380298337,3599586.686397,5819391.659845},
        {47.665765608135,7.532530252396,3389860.774004,5281869.239226},
        {54.714992333813,8.499027339833,3467781.947036,6065176.417740}
    };
    for(const auto& pt:points)
    {
        double lat=pt[0],lon=pt[1],e,n;
        assert(toDhdn(p+header,lat,lon));
        project(lat,lon,e,n);
        assert(std::hypot(e-pt[2],n-pt[3])<.1);
    }
    // Raw DWD grid cells, north first. February 2024 retains all 29 days.
    struct Example {double lat,lon; int cell; double g0,d0,gLeap,dLeap,gLast,dLast;};
    const Example examples[]={
        {52.52,13.405,179060,16.74,13.04,34.03,23.64,19.25,11.82},
        {50.0259,8.5213,366425,16.12,14.83,40.75,28.97,21.05,13.76},
        {53.5511,9.9937,109503,17.86,13.76,25.85,21.83,15.89,10.21},
        {48.1372,11.5756,502029,33.90,23.65,51.92,30.35,27.47,15.19},
        {50.7753,6.0839,308701,15.09,13.07,35.54,27.02,24.28,13.94},
        {51.15,14.99,274010,18.17,13.91,32.78,24.17,22.71,12.69}
    };
    auto same=[](double a,double b){return std::abs(a-b)<1.e-8;};
    for(const auto& r:examples)
    {
        assert(at(r.lat,r.lon) && out.cell==r.cell);
        assert(same(out.ghi[0][0],r.g0) && same(out.dhi[0][0],r.d0));
        assert(same(out.ghi[3][1],r.gLeap) && same(out.dhi[3][1],r.dLeap));
        assert(same(out.ghi[4][11],r.gLast) && same(out.dhi[4][11],r.dLast));
    }
    assert(at(52.52094157590734,13.405027047529769) && out.cell==179060); // centre
    assert(at(52.5255,13.405) && out.cell==179060-columns); // crosses edge only after datum shift
    assert(!at(50.70447694383455,8.305309613414957)); // January 2021 DHI>GHI
    assert(!at(48.2082,16.3738) && !at(48.5734,7.7521) && !at(50.8514,5.6909));
    assert(!at(std::numeric_limits<double>::quiet_NaN(),10.));
    assert(!at(51.,std::numeric_limits<double>::infinity()));
    assert(!lookup(p,size-1,52.52,13.405,out));
    assert(!lookup(p,32,52.52,13.405,out));
    p[0]^=1;
    assert(!at(52.52,13.405));
    p[0]^=1;
    const auto record=recordsStart+(read32(p+indexStart+179060*4)-1)*stride;
    p[record+stride-1]=255; // corrupt just the last DHI
    assert(!at(52.52,13.405) && out.cell==-1 && out.ghi[0][0]==0.);
}

int main(int argc,char** argv)
{
    boundaries();
    if(argc==1)
    {
        std::puts("PASS: raster boundaries. Pass Germany-2021-25.dwd to verify data and projection.");
        return 0;
    }
    std::ifstream input(argv[1],std::ios::binary|std::ios::ate);
    const auto length=static_cast<std::streamoff>(input.tellg());
    if(!input || length<=0 || length>100000000) return 1;
    std::vector<unsigned char> data(static_cast<std::size_t>(length));
    if(!input.seekg(0).read(reinterpret_cast<char*>(data.data()),length)) return 1;
    verifyGrid(data);
    std::puts("PASS: local radiation, BKG projection, raw DWD months, boundaries and invalid data.");
    return 0;
}
