#include "../Source/Solarwerk/SolarRecommendation.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using namespace solar;

static void match(const economics::Report& year,const economics::Report& expected)
{
    assert(year.valid && expected.valid);
    assert(std::abs(year.generated-expected.generated)<1.e-7);
    assert(std::abs(year.annualUsed-expected.annualUsed)<1.e-7);
    assert(std::abs(year.annual-expected.annual)<1.e-7);
}

int main()
{
    auto game=std::make_unique<Game>();
    auto& b=game->cfg;
    b.site=Site::Tile;
    b.city=1;
    b.homeStyle=0;
    HouseEditor::selectHouse(b);
    b.resetPose();
    b.panel=0;
    b.count=2;
    b.unit=0;
    b.configureStations();
    game->budgetCents=baseBudget;
    game->plan(true);
    assert(b.count==2 && b.panel==0 && b.unit==0);
    const auto quoted=quote(b,baseBudget);
    assert(quoted.valid());
    const auto base=economics::Cache{}.projection(b,Policy::Self);
    const auto previous=b.forecast().generated(0);
    std::printf("Berlin, 2 x 500 no storage, old typical %.7f dated %.7f\n",previous,base.generated);
    std::fflush(stdout);
    const auto homes=recommend::panelYears(b,Policy::Self,nullptr,.3797,120.,.08);
    match(homes[0],base);
    assert(std::abs(previous-base.generated)>.01);
    usage::Timeline loads;
    for(int h=0;h<8760;++h) loads.push_back({h,60,h%24>=7 && h%24<=16?120.:420.});
    const auto selected=recommend::plan(b,quoted,loads,.3797,120.,.08);
    const auto guides=recommend::panelYears(b,Policy::Self,&loads,.3797,120.,.08);
    match(guides[0],selected);
    for(int i=0;i<panelCount;++i)
    {
        assert(homes[i].valid && guides[i].valid);
        assert(std::abs(homes[i].generated-guides[i].generated)<1.e-6);
        std::printf("panel %d home %.7f guided %.7f\n",i,homes[i].generated,guides[i].generated);
    }
    assert(std::abs(guides[0].annualUsed-homes[0].annualUsed)>.01);
    std::fflush(stdout);
    b.count=4;
    b.unit=2;
    b.panel=1;
    b.configureStations();
    game->plan(true);
    assert(b.count==4 && b.unit==2 && b.panel==1);
    const auto own=quote(b,baseBudget);
    const auto withStorage=recommend::plan(b,own,loads,.41,150.,.03);
    const auto bank=recommend::panelYears(b,Policy::Self,&loads,.41,150.,.03);
    match(bank[1],withStorage);
    std::printf("Berlin, 4 x 480 with storage, old typical %.7f guided %.7f actual %.7f\n",
        b.forecast().generated(b.column(Policy::Self)),bank[1].generated,withStorage.generated);
    std::puts("PanelForecastTests passed");
}
