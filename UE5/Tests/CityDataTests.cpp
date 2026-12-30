#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarReport.h"
#include "../Source/Solarwerk/SolarPdf.inl"
#include "../Source/Solarwerk/SolarPark.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <set>

using namespace solar;
namespace fs=std::filesystem;
namespace
{
void install(Game& g)
{
    g.cfg.assignJob(int(Site::Garden));
    g.cfg.count=2;
    g.cfg.unit=0;
    g.plan(true);
    assert(g.reviewOrder() && g.approveOrder());
    g.tick(freightSeconds);
    for(int i=0;i<4;++i) { assert(g.openBox()); g.tick(boxSeconds); }
    assert(g.beginInstallation());
    for(int i=0;i<300 && !g.live();++i)
    {
        if(g.meterPending()) assert(g.meterAction(1));
        else if(g.batchable()) assert(g.crew()>0);
        else
        {
            if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            if(g.fastening() && !g.driver) g.tool();
            assert(g.use(true,1.,true)==Result::Ok);
        }
    }
    assert(g.reply(g.requiredReply())==Result::Ok && g.beginUpgrade());
    g.phone=false;
}
void checkPDF(const Game& g,const Life& l)
{
    using namespace report::paper;
    const auto pdf=report::pdf(g,l);
    assert(pdf.starts_with("%PDF-1.4") && pdf.ends_with("%%EOF\n"));
    int i=g.cfg.city;
    double em=0.;
    const double lat=weather::latitudes[i],lon=weather::longitudes[i];
    const auto location=num(std::abs(lat),4)+(lat<0.?"° S, ":"° N, ")+num(std::abs(lon),4)+(lon<0.?"° W":"° O");
    assert(pdf.find(literal(weather::names[i],false,em)+"    /    ")!=std::string::npos);
    assert(pdf.find(literal(location,false,em))!=std::string::npos);
    assert(pdf.find("NASA POWER 2021-2025 Tagesmittel")!=std::string::npos);
    assert((pdf.find("DWD 2005-2024")!=std::string::npos)==(i<3 && l.weatherHours()>0.));
    if(!l.weatherHours())
    {
        // 29 Feb and 28 Feb share a sample. The two fractional endpoints
        // of this forecast therefore complete exactly one calendar year.
        int wh=0;
        for(int m=0;m<12;++m)
            for(int d=1;d<=weather::days[m];++d) wh+=energy::record(i,m,d)[0];
        const auto row=pdf.find("(Jahr) Tj ET");
        assert(row!=std::string::npos);
        const auto cell=pdf.find('(',row+1);
        assert(cell!=std::string::npos);
        const auto value=pdf.substr(cell+1,pdf.find(')',cell)-cell-1);
        // Allow both rounding directions at a half-hundredth of a kWh.
        assert(value==num(wh*.001+1.e-7) || value==num(wh*.001-1.e-7));
    }
}
}
int main(int argc,char** argv)
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    static_assert(std::size(weather::sites)==weather::cityCount && std::size(weather::ids)==weather::cityCount);
    assert(std::string_view(weather::ids[0])=="munich" && std::string_view(weather::ids[1])=="berlin" &&
           std::string_view(weather::ids[2])=="hamburg");
    auto g=std::make_unique<Game>(),saved=std::make_unique<Game>();
    auto l=std::make_unique<Life>(),loaded=std::make_unique<Life>();
    auto bench=std::make_unique<TestBench>();
    install(*g);
    const fs::path file=fs::temp_directory_path()/("SolarCity-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".swa");
    const auto path=file.wstring();
    assert(!fs::exists(file));
    Build park{Site::Park};
    park.unit=1; park.panel=2; park.count=4; park.resetPose();
    const bool full=argc>1 && std::string_view(argv[argc-1])=="--all";
    constexpr int lastGrid=weather::cityCount-int(std::size(weather::outer))-1;
    int points=0,award=0;
    std::set<std::string_view> ids;
    for(int i=0;i<weather::cityCount;++i)
    {
        assert(*weather::ids[i] && *weather::names[i] && ids.insert(weather::ids[i]).second);
        park.city=g->cfg.city=i;
        l->begin(g->cfg,g->settledPolicy,2028,2,29,8.25);
        l->setInvestment(g->receipt.total,g->upgrade.spentCents);
        l->autoEvents=false;
        l->advance(g->cfg,g->settledPolicy,7.);
        assert(archive::save(path.c_str(),*g,*l,156));
        assert(archive::load(path.c_str(),*saved,*loaded,award));
        assert(saved->cfg.city==i && loaded->currentBuild(saved->cfg) && award==156);
        assert(loaded->total.pv==l->total.pv && loaded->hour==15.25 && loaded->day==29);
        // Always round-trip the whole catalogue. Include the first and last
        // grid cells, every outer region and integer boundaries in the quick PDF run.
        if(!full && i>27 && i<lastGrid && i!=127 && i!=128 && i!=255 && i!=256 && i!=512 && i!=1024) continue;
        ++points;
        if(full && i%200==0) { std::printf("Checking %d: %s\n",i,weather::ids[i]); std::fflush(stdout); }
        checkPDF(*saved,*loaded);
        if(i==1 || i==weather::cityCount-1)
        {
            assert(loaded->setWeatherTest(energy::Irradiance::Sunny));
            checkPDF(*saved,*loaded);
        }
        double annual=0.;
        for(int m=0;m<12;++m) annual+=parkPotential(park,m);
        assert(annual>0. && std::isfinite(annual));
        bench->open(g->cfg,g->settledPolicy,*l,false,0);
        assert(bench->setLoad(0,1,1320,90));
        const auto schedule=bench->loadAt(0);
        assert(bench->cycle(1,1));
        const int unit=bench->setup(1).unit;
        bench->advance(24.);
        const auto elapsed=bench->elapsed;
        const int next=(i+1)%weather::cityCount;
        assert(bench->setCity(next) && !bench->setCity(next));
        assert(bench->elapsed==elapsed && bench->loadAt(0)==schedule && bench->setup(1).unit==unit);
        for(int j=0;j<3;++j) assert(bench->setup(j).city==next && bench->live(j).currentBuild(bench->setup(j)));
        assert(l->currentBuild(g->cfg) && g->cfg.city==i && l->hour==15.25);
    }
    for(int invalid:{-1,weather::cityCount})
    {
        park.city=g->cfg.city=invalid;
        assert(!archive::canSave(*g,*l) && !archive::save(path.c_str(),*g,*l));
        assert(report::pdf(*g,*l).empty() && !parkPotential(park,3) && !bench->setCity(invalid));
        bench->open(saved->cfg,saved->settledPolicy,*loaded,true,0,2,invalid);
        assert(bench->city()==(invalid<0?0:weather::cityCount-1));
        assert(archive::load(path.c_str(),*saved,*loaded,award) && saved->cfg.city==weather::cityCount-1);
    }
    assert(fs::remove(file));
    std::printf("Archive: %d/%d unique sites; PDF + park + shared A/B/C: %d sites; invalid bounds 2/2\n",
        int(ids.size()),weather::cityCount,points);
    if(argc>1+int(full))
    {
        for(int i=1;i<=5;++i)
        {
            const auto old=(fs::path(argv[1])/("LegacyV"+std::to_string(i)+".swa")).wstring();
            assert(archive::load(old.c_str(),*saved,*loaded,award) && saved->cfg.city>=0 && saved->cfg.city<3);
            assert(loaded->currentBuild(saved->cfg));
        }
        std::puts("Legacy V1-V5 read-only 5/5");
    }
}
