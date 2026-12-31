#include "../Source/Solarwerk/SolarFirstGuide.h"
#include "../Source/Solarwerk/SolarHouseControls.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <initializer_list>

using namespace solarintro;

static void checkProgress()
{
    // Missing preference in an existing installation, and corrupt preferences.
    for(int value:{0,-1,3,INT_MIN,INT_MAX})
        assert(Progress::restore(value,INT_MAX)==Progress{});
    assert(Progress::restore(int(Mode::Guided),-1).seen==0);
    assert(Progress::restore(int(Mode::Expert),INT_MAX).seen==mask);
    Guide guide;
    assert(!guide.show(Page::Location));
    guide.start();
    assert(guide.tour() && guide.page==Page::Welcome);
    guide.back();
    assert(guide.page==Page::Welcome);
    guide.next();
    assert(guide.page==Page::Goal);
    guide.next();
    assert(guide.page==Page::Stages);
    guide.back();
    assert(guide.page==Page::Goal);
    guide.next();
    guide.next();
    guide.next();
    assert(guide.page==Page::Choice && !guide.show(Page::Live));
    assert(Guide::bit(Page::LibraryTip)==0 && Guide::bit(Page::Location)==1);
    assert(Guide::bit(Page::StartLive)==(1<<18));
    Guide guided=guide;
    guided.choose(false);
    assert(guided.page==Page::LibraryTip && guided.tour() && guided.saved.mode==Mode::Guided);
    assert(!guided.show(Page::Location) && guided.saved.seen==0);
    Guide back=guided;
    back.back();
    assert(!back.open());
    guided.next();
    assert(!guided.open() && guided.saved.seen==0);
    guided.start();
    assert(!guided.open());
    guided.start(true);
    guided.next(); guided.next(); guided.next();
    guided.choose(false);
    assert(!guided.open());
    guide.choose(true);
    assert(!guide.open());
    guide.start();
    assert(!guide.open() && !guide.show(Page::Live));
    guide.start(true);
    assert(guide.expertFocus && guide.replay);
    guide.back();
    assert(!guide.open() && guide.saved.mode==Mode::Expert);
    guide.start(true);
    guide.choose(false);
    assert(!guide.open() && guide.saved.mode==Mode::Guided);
    for(Page invalid:{Page::None,Page::Welcome,Page::Choice,Page::Count,Page(100)})
        assert(!guide.show(invalid));

    for(int i=int(Page::Location);i<int(Page::Count);++i)
    {
        const Page topic=Page(i);
        assert(guide.show(topic) && !guide.tour() && guide.point==0);
        assert(!guide.show(Page::Tariff) && guide.page==topic);
        guide.point=3;
        guide.dismiss();
        assert(!guide.open() && (guide.saved.seen & Guide::bit(topic)));
        const auto stored=guide.saved;
        guide={};
        guide.saved=Progress::restore(int(stored.mode),stored.seen);
        guide.start();
        assert(guide.saved==stored && !guide.open() && !guide.show(topic));
    }
    assert(guide.saved.seen==mask);
    guide.start(true);
    guide.choose(false);
    assert(guide.saved.seen==0 && guide.show(Page::Location));
    guide.dismiss(true);
    assert(guide.saved.mode==Mode::Expert && !guide.show(Page::Live));
    guide.saved.mode=Mode::Guided; // Re-enable in settings, keeping previous tips read.
    assert(!guide.show(Page::Location) && guide.show(Page::Live));
}

static bool overlap(Area a,Area b)
{
    return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;
}

static void checkTarget(Area target,float extraX=0,float extraY=0)
{
    Path path;
    path.stops[path.count++]={target,1};
    const Area card=path.sheet(0);
    // The tree button sits under the toolbar. Its tip must never cover
    // either the old PV value, the preview or the direct-light percentage.
    if(target.y==122 && target.x>=1039)
        assert(!overlap(card,Area{29,25,971,64}));
    assert(card.x>=-extraX && card.y>=-extraY);
    assert(card.x+card.w<=1440+extraX && card.y+card.h<=810+extraY);
    assert(!overlap(card,target));
    const Area controls[]={Path::back(card),Path::next(card),Path::close(card),Path::mute(card)};
    for(const auto& button:controls)
    {
        assert(button.hit(button.center(),button.mid()) && button.hit(button.x,button.y));
        assert(!button.hit(button.x+button.w,button.mid()));
        assert(!button.hit(button.center(),button.y+button.h));
        assert(button.x>=card.x && button.y>=card.y);
        assert(button.x+button.w<=card.x+card.w && button.y+button.h<=card.y+card.h);
        for(const auto& other:controls) if(&other!=&button) assert(!overlap(button,other));
    }
}

static void checkTrialInput()
{
    Guide guide;
    guide.choose(false);
    assert(guide.show(Page::Compare));
    assert(!guide.trialInput(true,true,true,true)); // Read-only upgrade pair.
    assert(!guide.trialInput(false,false,true,false)); // No second eligible model.
    assert(!guide.trialInput(false,true,false,false));
    assert(guide.point==0 && guide.open());
    assert(guide.trialInput(false,true,true,false)); // E, or B/C device arrows.
    assert(guide.open() && guide.point==1 && !guide.saved.seen);
    assert(guide.trialInput(false,true,true,false) && guide.point==1);
    for(int days:{1,7,30}) assert(!Guide::oneYear(days,1));
    assert(!Guide::oneYear(365,2) && Guide::oneYear(365,1));
    assert(!guide.yearStep(true,false,Guide::oneYear(30,1)) && guide.point==1);
    assert(guide.yearStep(true,true,false) && guide.point==2);
    assert(guide.yearStep(true,false,Guide::oneYear(365,1)) && guide.point==3);
    assert(!guide.yearStep(false,false,false) && guide.point==0);
    assert(guide.yearStep(false,true,false) && guide.point==1);
    assert(guide.yearStep(false,false,true) && guide.point==2);
    assert(guide.trialInput(false,true,false,true)); // J opens the annual balance.
    assert(!guide.open() && !guide.show(Page::Compare));
    assert(guide.show(Page::Upgrade));
    assert(!guide.trialInput(false,true,true,true));
    assert(guide.page==Page::Upgrade);
}

static void checkStartLive()
{
    assert(Guide::scoreTopic(true,false,false,true)==Page::StartLive);
    assert(Guide::scoreTopic(false,false,false,true)==Page::None);
    assert(Guide::scoreTopic(true,true,false,true)==Page::None);
    assert(Guide::scoreTopic(true,false,true,true)==Page::None);
    assert(Guide::scoreTopic(true,false,false,false)==Page::None);
    Guide guide;
    guide.choose(true);
    assert(!guide.show(Page::StartLive));
    guide.choose(false);
    assert(guide.show(Page::StartLive));
    guide.dismiss();
    assert(!guide.show(Page::StartLive) && guide.show(Page::Live));
    guide.saved=Progress::restore(int(Mode::Guided),(1<<18)-1);
    assert(!(guide.saved.seen & Guide::bit(Page::StartLive)));
    assert(guide.saved.seen & Guide::bit(Page::Tariff));
}

int main()
{
    checkProgress();
    checkTrialInput();
    checkStartLive();
    // GuideTargets fixtures in HUD units. Engine-only controls cannot be
    // included in this standalone test. Include both branches of wide rows.
    const Area targets[]={
        {274,335,190,43},{274,411,190,43},{76,335,190,43},{1198,737,174,40},{1012,737,360,40},
        {94,330,450,62},{94,535,450,56},{508,80,269,50},{790,80,303,50},{687,584,193,42},
        {946,145,400,65},{94,145,400,65},{520,145,400,65},{94,264,1252,68},
        {44,678,668,52},{500,216,440,216},{30,129,339,39},{377,129,339,39},
        {286,66,82,39},{1215,6,188,40},{509,6,188,40},{704,6,188,40},{416,63,121,45},
        {897,465,38,37},{855,158,67,34},{24,6,40,40},{44,112,1352,88},
        {78,485,398,53},{712,63,135,45},
        {1039,122,113,47},{1277,122,113,47},{42,56,945,30},
        {49,264,877,37},{49,264,433,37},{985,204,396,158},
        {30,563,275,45},{109,231,294,48},{691,231,42,46},
        {76,228,388,48},{76,400,388,48},{1009,426,378,54},
        {56,236,168,40},{229,236,168,40},{56,281,168,40},
        {95,636,133,50},{234,636,133,50},{373,636,133,50},
        {739,300,616,35},{739,336,616,39},{739,374,616,180},
        {1038,514,356,55},{1038,225,356,79},{885,246,460,210},{1257,622,88,48},
        {285,280,458,62},{285,398,458,62},{285,516,458,62}
    };
    int checked=0;
    for(const auto target:targets) {checkTarget(target);++checked;}
    namespace H=solar::houseui;
    for(bool furniture:{true,false})
    {
        const auto row=H::object(0,furniture);
        const auto item=Path::furnitureItem(row);
        assert(item.actionable && item.target.hit(row.x+12,item.target.mid()));
        assert(item.target.hit(row.x+368,item.target.mid()));
        assert(!item.target.hit(row.x+row.w,item.target.mid()));
    }
    for(auto button:{H::catalogue,H::object(0,true),H::object(0,false),H::electric})
    {
        checkTarget({button.x,button.y,button.w,button.h});
        ++checked;
    }
    // Only the live HUD is docked. Test plain, compact, tall and ultrawide.
    const Area live[]={
        {520,35,212,46},{995,717,261,69},{35,726,130,51},{173,726,130,51},
        {587,726,130,51},{449,726,130,51},{744,91,212,46},{968,91,212,46},
        {731,726,92,51},{520,91,212,46},{520,91,66,46}
    };
    struct Dock {float scale,extraX,extraY;};
    for(const Dock dock:{Dock{1,0,0},Dock{.89f,0,0},Dock{.78f,0,0},Dock{.78f,315,0},Dock{.78f,0,135}})
    for(auto target:live)
    {
        const bool top=target.mid()<230;
        const float ax=top?1440.f:720.f,ay=top?0.f:810.f;
        target.x=ax+(top?dock.extraX:0.f)+dock.scale*(target.x-ax);
        target.y=ay+(top?-dock.extraY:dock.extraY)+dock.scale*(target.y-ay);
        target.w*=dock.scale;
        target.h*=dock.scale;
        checkTarget(target,dock.extraX,dock.extraY);
        ++checked;
    }
    std::printf("PASS first run, replay, preferences, %d topics once, %d HUD targets\n",tips,checked);
}
