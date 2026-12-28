// Run from the VS developer shell: node UE5/Tests/CheckSiteLinks.mjs.
// Use the actual model, input and HUD rectangles. No UE build or browser.
import assert from 'node:assert/strict'
import {readFileSync,writeFileSync,mkdtempSync,unlinkSync,rmdirSync,existsSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
import {fileURLToPath} from 'node:url'
import {execFileSync} from 'node:child_process'
const source=fileURLToPath(new URL('../Source/Solarwerk',import.meta.url))
const read=file=>readFileSync(join(source,file),'utf8').replaceAll('\r','')
const front=read('SolarFront.h'),materials=read('SolarMaterials.inl'),pawn=read('SolarRuntime.h')
const guard=/^#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING\n[\s\S]*?^#endif/gm
for(const file of ['SolarFront.h','SolarMaterials.inl','SolarRuntime.h','SolarRuntime.cpp','SolarHUD.cpp','SolarHousehold.cpp']){
    const remaining=read(file).replace(guard,'')
    assert.doesNotMatch(remaining,/SiteInput|SiteEnabled|SiteLinks|LaunchURL|https:\/\/miniminipower\.com|Angebot anfragen ↗|Mini Power ↗/,file)
}
assert.match(read('SolarRuntime.cpp'),/else if\(SiteInput\(PC\)\) return;/)
assert.match(read('SolarHUD.cpp'),/PlayerView->VisibleSiteLinks\(\)/)
assert.match(materials,/Links=Saved && P.SiteEnabled\(\)/)
const cpp=String.raw`
#include "SolarModel.h"
#include <cassert>
#include <cstdio>
#include <string>
#define PLATFORM_WINDOWS 1
#define UE_BUILD_DEVELOPMENT 1
#define UE_BUILD_SHIPPING 0
#define TEXT(x) x
using int32=int;
using TCHAR=char;
struct FMath { static int Max(int a,int b){return std::max(a,b);} };
${front.slice(front.indexOf('namespace solarfront'),front.indexOf('namespace solarui'))}
namespace EKeys { enum {LeftMouseButton}; }
struct APlayerController {
    float x=0,y=0;
    bool click=true,cursor=true,bShowMouseCursor=true;
    bool WasInputKeyJustPressed(int k) const {return click && k==EKeys::LeftMouseButton;}
};
namespace solarrun {
bool Pointer(APlayerController* p,float& x,float& y){x=p->x;y=p->y;return p->cursor;}
}
struct FString {bool empty=true;bool IsEmpty() const{return empty;}};
bool preview=false;
namespace FCommandLine { const char* Get(){return "";} }
namespace FParse { bool Param(const char*,const char*){return preview;} }
std::string url;
int visits=0;
bool failed=false;
namespace FPlatformProcess {
void LaunchURL(const char* target,std::nullptr_t,FString* error){url=target;++visits;error->empty=!failed;}
}
namespace solarupgrade::catalog {constexpr int tigo=4;}
namespace solarupgrade::placement {constexpr int screen=3;}
struct ASolarPawn {
    solar::Game Session;
    solar::Life Life;
    int AppView=0,CaptureIndex=-1,UpgradePlan=0,UpgradeChoice=0,TigoPanel=0;
    bool Paused=false,SettingsOpen=false,MaterialsOpen=false,RadioList=false,PlanHelp=false;
    bool TigoConfirm=false,UpgradeComparing=false,park=false;
    double ArrayReveal=0.;
    enum class Page {Home,Other}; Page Front=Page::Home;
    enum class Report {Score,Months,App}; Report ReviewPage=Report::Score;
    struct {bool open=false;} StartTime;
    struct {bool active=false;bool IsValid() const{return active;}} Tour;
    bool ParkDashboard() const{return park;}
    std::string notice;
    void Message(const char* status){notice=status;}
    ${pawn.match(/bool SiteEnabled\(\) const[\s\S]*?bool SiteInput\(APlayerController\* PC\);/)[0]}
};
${materials.slice(materials.indexOf('namespace solarmaterials'),materials.indexOf('void ASolarPawn::ExportMaterials')).replace(/^#include "Misc\/.*"$/gm,'')}
using namespace solarfront;
int checks=0,buttons=0,collisions=0;
bool separate(Rect a,Rect b){
    return a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y;
}
int main(int argc,char**){
    preview=argc>1;
    static ASolarPawn p;
    APlayerController pc;
    auto& g=p.Session;
    auto miss=[&](){int n=visits;assert(!p.SiteInput(&pc) && n==visits);++checks;};
    auto row=[&](const SiteLinks& links,std::initializer_list<Rect> neighbors){
        assert(p.VisibleSiteLinks()==&links && separate(links.website,links.quote));
        for(auto r:{links.website,links.quote}){
            if(!r.w) continue;
            assert(r.x>=0 && r.y>=0 && r.w>=120 && r.h>=32 && r.x+r.w<=1440 && r.y+r.h<=810);
            for(auto other:neighbors){assert(separate(r,other));++collisions;}
            pc.x=r.center();pc.y=r.mid();
            auto n=visits;
            assert(p.SiteInput(&pc) && visits==n+1);
            assert(url==(r.x==links.website.x?"https://miniminipower.com/":"https://miniminipower.com/pages/angebotsanfrage#solarwerk"));
            ++buttons;
            pc.click=false;miss();pc.click=true;
            pc.cursor=false;miss();pc.cursor=true;
            pc.bShowMouseCursor=false;miss();pc.bShowMouseCursor=true;
            p.Tour.active=true;assert(bool(p.VisibleSiteLinks())==preview);miss();p.Tour.active=false;
            p.CaptureIndex=0;miss();p.CaptureIndex=-1;
            p.Paused=true;miss();p.Paused=false;
            p.MaterialsOpen=true;miss();p.MaterialsOpen=false;
            p.SettingsOpen=true;miss();p.SettingsOpen=false;
            pc.x=r.x+r.w;miss();pc.x=r.center();
        }
    };
    assert(!homeLinks.website.w && homeLinks.quote.x==809 && homeLinks.quote.y==archiveQuick.y);
    row(homeLinks,{entry(2),parkLaunch,archiveQuick,loadFromHome,quitHome,{809,735,275,48},{968,91,436,522}});
    pc.x=1116;pc.y=homeLinks.quote.mid();miss(); // Former quote center is now empty.
    pc.x=homeLinks.quote.center();
    p.RadioList=true;miss();p.RadioList=false;
    p.Front=ASolarPawn::Page::Other;miss();p.Front=ASolarPawn::Page::Home;
    p.AppView=9;miss();p.AppView=8;miss();p.AppView=0;
    g.cfg={solar::Site::Garden,0,2,2};g.plan(true);
    row(planLinks,{help,restore,rotateView,toggleScene,designBox,{598,28,244,61},{1048,90,343,46}});
    p.PlanHelp=true;miss();p.PlanHelp=false;
    g.houseEdit.tools.outlet.active=true;miss();g.houseEdit.tools.outlet.active=false;
    assert(g.reviewOrder());
    row(orderLinks,{orderPDF,purchase,cancel,{598,28,244,61},{544,124,676,629}});
    pc.x=orderPDF.center();pc.y=orderPDF.mid();miss();
    assert(g.approveOrder());
    g.step=solar::Step::Finish;g.stage=solar::Stage::Work;g.phone=true;
    row(scoreLinks,{simulate,day,phone,annual,newPlan,homeMenu,saveLab,{52,38,450,735}});
    p.park=true;miss();p.park=false;
    g.review.compare=true;miss();g.review.compare=false;
    p.ReviewPage=ASolarPawn::Report::Months;miss();p.ReviewPage=ASolarPawn::Report::App;miss();
    p.ReviewPage=ASolarPawn::Report::Score;g.phone=false;miss();
    assert(g.beginUpgrade());p.Life.begin(g.cfg,g.settledPolicy,2027,1,1,9.);
    assert(!p.VisibleSiteLinks());
    pc.y=164;pc.x=597;miss();pc.x=805;miss(); // Former live-view outbound links.
    p.StartTime.open=true;miss();p.StartTime.open=false;
    p.AppView=1;miss();p.AppView=6;
    for(p.UpgradeChoice=0;p.UpgradeChoice<g.upgradeCount() && !p.VisibleSiteLinks();++p.UpgradeChoice){}
    row(upgradeLinks,{upgradePDF,shopReset,shopLeft,shopRight,{30,30,1036,94},{1081,79,329,45},{30,129,1380,39}});
    p.UpgradeComparing=true;miss();p.UpgradeComparing=false;
    p.TigoConfirm=true;miss();p.TigoConfirm=false;
    p.UpgradePlan=3;miss();p.UpgradePlan=0;
    failed=true;assert(p.SiteInput(&pc) && !p.notice.empty());
    pc.x=upgradePDF.center();pc.y=upgradePDF.mid();miss();
    pc.x=solarmaterials::email.center();pc.y=solarmaterials::email.mid();miss();
    std::printf("PASS: %d visible buttons, %d non-overlap checks, %d blocked clicks, launch failure reported.\n",buttons,collisions,checks);
}
`
const folder=mkdtempSync(join(tmpdir(),'solar-site-'))
const windows=process.platform==='win32'
try {
    writeFileSync(join(folder,'site.cpp'),cpp)
    const flags=windows?['/nologo','/std:c++20','/EHsc','/utf-8','/I'+source,'site.cpp']:['-std=c++20','-I'+source,'site.cpp','-o','site']
    execFileSync(windows?'cl':'c++',flags,{cwd:folder,stdio:'inherit'})
    for (const args of [[],['-SolarSitePreview']])
        execFileSync(join(folder,windows?'site.exe':'site'),args,{cwd:folder,stdio:'inherit'})
} finally {
    for(const f of ['site.cpp','site.obj','site.exe','site']) if(existsSync(join(folder,f))) unlinkSync(join(folder,f))
    rmdirSync(folder)
}
