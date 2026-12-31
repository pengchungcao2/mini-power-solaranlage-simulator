#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace solar;
namespace fs=std::filesystem;
using Local=weather::LocalClimate;
using Bytes=archive::Bytes;
Bytes bytes(const fs::path& path)
{
    std::ifstream in(path,std::ios::binary);
    assert(in);
    return {std::istreambuf_iterator<char>(in),{}};
}
void write(const fs::path& path,const Bytes& data)
{
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));
    assert(out);
}
std::vector<fs::path> weatherFiles(const fs::path& slot)
{
    std::vector<fs::path> files;
    for(const auto& item:fs::directory_iterator(slot.parent_path()))
        if(item.path().filename().wstring().starts_with(slot.filename().wstring()+L".weather."))
            files.push_back(item.path());
    return files;
}
Local weatherAt(int index)
{
    Local weather;
    weather.source=2;
    weather.cell=index;
    weather.year=index==1?2024:0;
    weather.latitude=50.52123+index;
    weather.longitude=10.38123;
    for(int m=0;m<12;++m)
    {
        weather.ghi[m]=32.+index*35.+m;
        weather.dhi[m]=15.+index*5.+m;
    }
    assert(weather.valid());
    return weather;
}
struct WeatherHome
{
    Game g;
    Life l;
    int award=156;
    void start()
    {
        g.cfg.assignJob(int(Site::Garden));
        g.cfg.count=2;
        g.cfg.unit=0;
        g.cfg.panel=1;
        g.cfg.city=2;
        g.cfg.headingDeg=25;
        g.plan(true);
        assert(g.reviewOrder() && g.approveOrder());
        g.tick(freightSeconds);
        for(int i=0;i<4;++i){ assert(g.openBox()); g.tick(boxSeconds); }
        assert(g.beginInstallation());
        for(int k=0;k<200 && !g.live();++k)
        {
            if(g.batchable()) assert(g.crew()>0);
            else
            {
                if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
                if(g.fastening() && !g.driver) g.tool();
                assert(g.use(true,1.,true)==Result::Ok);
            }
        }
        assert(g.reply(g.requiredReply())==Result::Ok && g.finished() && g.beginUpgrade());
        g.phone=false;
        climate({});
    }
    void climate(const Local& value)
    {
        g.cfg.localWeather=value;
        l.begin(g.cfg,g.settledPolicy,2027,1,1,0.);
        l.setInvestment(g.receipt.total,g.upgrade.spentCents);
        assert(archive::canSave(g,l));
    }
    bool save(const fs::path& path,std::wstring_view name={})
    {
        return archive::save(path.wstring().c_str(),g,l,award,name);
    }
    void check(const fs::path& path,const Local& expected,bool warm=false,bool recover=false)
    {
        const auto name=path.wstring();
        auto chosen=archive::inspectSlot(name.c_str());
        assert(chosen && chosen->backup==recover);
        auto preview=warm?archive::prepare(chosen->source):archive::Preview{};
        bool reused=false;
        assert(archive::load(name.c_str(),g,l,award,nullptr,preview,&reused,chosen));
        assert(reused==warm && g.cfg.localWeather==expected && g.original.localWeather==expected);
        assert(l.currentBuild(g.cfg) && award==156);
    }
};

void relocated(const fs::path& dir,WeatherHome& a,WeatherHome& b)
{
    const auto slot=dir/"Relocated.swa";
    a.start();
    const auto legacy=a.g.cfg;
    assert(a.save(slot));
    auto location=weatherAt(2);
    location.source=27;
    assert(a.g.setInstalledLocation(0,location.source,location));
    assert(a.g.adjustInstalled(0,1,3,true));
    assert(a.g.commitInstalled(a.l) && a.save(slot));
    for(bool warm:{false,true})
    {
        b.check(slot,location,warm);
        assert(b.g.cfg.city==location.source && b.g.cfg.headingDeg==legacy.headingDeg+3);
        assert(b.g.balanceCents==a.g.balanceCents && !b.g.panelMove.adjusted());
    }
    b.check(dir/"Relocated.swa.bak",{});
    assert(b.g.cfg.city==legacy.city && b.g.cfg.headingDeg==legacy.headingDeg);
    std::puts("PASS changed operating site and compass with unchanged archive format, legacy backup and warm preview");
}

void rotation(const fs::path& dir,WeatherHome& a,WeatherHome& b)
{
    const auto slot=dir/"Weather.swa",backup=dir/"Weather.swa.bak",city=dir/"City.swa";
    const auto first=weatherAt(1),second=weatherAt(2);
    a.start();
    assert(a.save(city) && weatherFiles(city).empty());
    a.climate(first);
    assert(a.save(slot));
    const auto portable=bytes(slot);
    assert(bytes(city)==portable && weatherFiles(slot).size()==1);
    b.check(slot,first);
    b.check(slot,first,true);
    assert(b.save(slot) && !fs::exists(backup)); // unchanged autosave
    a.climate(second);
    assert(a.save(slot) && bytes(slot)==portable && bytes(backup)==portable);
    assert(weatherFiles(slot).size()==2);
    b.check(slot,second,true);
    b.check(backup,first);
    const auto file=slot.wstring();
    auto chosen=archive::inspectSlot(file.c_str());
    assert(chosen && archive::renameSlot(file.c_str(),chosen->info.revision,L"Wetterhaus",chosen));
    assert(!archive::currentSlot(file.c_str(),chosen));
    b.check(slot,second);
    b.check(backup,first,true);
    assert(weatherFiles(slot).size()==2);
    a.climate({});
    assert(a.save(slot,L"Wetterhaus"));
    assert(bytes(slot)==bytes(backup) && weatherFiles(slot).size()==1);
    b.check(slot,{},true);
    b.check(backup,second);
    write(slot,{0,1,2});
    b.check(slot,second,true,true);
    assert(b.save(slot,L"Neu"));
    a.check(slot,second);
    b.check(backup,second,true);
    const auto locked=dir/"Weather.swa.bak.tmp";
    assert(fs::create_directory(locked));
    a.climate(first);
    assert(!a.save(slot));
    assert(fs::remove(locked) && weatherFiles(slot).size()==2);
    b.check(slot,second);
    b.check(backup,second);
    assert(a.save(slot));
    b.check(slot,first);
    b.check(backup,second);
    assert(weatherFiles(slot).size()==2);
    std::puts("PASS weather: identical bodies, main/backup rotation, city reset, rename, recovery and failed publication");
}

void damaged(const fs::path& dir,WeatherHome& a,WeatherHome& b)
{
    const auto slot=dir/"Local.swa",other=dir/"Other.swa",incoming=dir/"Incoming.swa";
    const auto first=weatherAt(1),second=weatherAt(2);
    auto moreDigits=first;
    moreDigits.latitude+=.000003;
    moreDigits.longitude-=.000002;
    a.climate(moreDigits);
    assert(a.save(slot));
    b.check(slot,first,true);
    const auto peer=weatherFiles(slot).at(0);
    const auto good=bytes(peer);
    a.climate(second);
    assert(a.save(other));
    assert(bytes(slot)==bytes(other));
    write(peer,bytes(weatherFiles(other).at(0)));
    b.check(slot,{});
    b.check(other,second);
    for(const int n:{0,1,32,int(good.size()),260,512})
    {
        auto wrong=good;
        wrong.resize(n);
        if(n) wrong.back()^=1;
        write(peer,wrong);
        b.check(slot,{},true);
    }
    assert(fs::remove(peer));
    b.check(slot,{});
    write(peer,good);
    b.check(slot,first,true);
    fs::copy_file(other,incoming);
    fs::rename(incoming,slot);
    b.check(slot,{}); // importing just a .swa cannot inherit another home's sidecar
    b.check(other,second);
    std::puts("PASS weather: 5 decimal coordinates, wrong slot, missing, truncated, corrupt, oversize and same-byte import");
}

void continued(const fs::path& dir,WeatherHome& a,WeatherHome& b)
{
    const auto slot=dir/"Daily.swa",backup=dir/"Daily.swa.bak";
    const auto first=weatherAt(1);
    a.climate(first);
    a.l.advance(a.g.cfg,a.g.settledPolicy,35.*24.);
    assert(a.l.days==35 && !a.l.recent.earlier.empty() && a.save(slot));
    b.check(slot,first,true);
    assert(b.l.recent.size()==a.l.recent.size());
    const auto pv=a.l.total.pv;
    for(int i=0;i<24;++i)
    {
        a.l.advance(a.g.cfg,a.g.settledPolicy,1.);
        b.l.advance(b.g.cfg,b.g.settledPolicy,1.);
        assert(a.l.total.pv==b.l.total.pv && a.l.total.gridIn==b.l.total.gridIn);
    }
    assert(a.l.total.pv>pv && b.save(slot));
    b.check(backup,first);
    assert(b.l.days==35 && b.l.total.pv==pv);
    b.check(slot,first);
    assert(b.l.days==36 && b.l.recent.size()==a.l.recent.size());
    std::puts("PASS weather: long daily history and identical energy after a warm restore");
}
}

int main()
{
    const auto dir=fs::current_path()/("Weather-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(dir));
    auto a=std::make_unique<WeatherHome>(),b=std::make_unique<WeatherHome>();
    rotation(dir,*a,*b);
    damaged(dir,*a,*b);
    continued(dir,*a,*b);
    relocated(dir,*a,*b);
    fs::remove_all(dir);
}
