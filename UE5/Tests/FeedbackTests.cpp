#include "../Source/Solarwerk/SolarEffects.h"
#include "../Source/Solarwerk/SolarPreferences.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
using namespace solar::sounds;

int heard[int(Cue::Count)]{};
void build(Site site)
{
    Game g;
    Frame before(g);
    auto check=[&](Cue expected=Cue::Count)
    {
        const Frame after(g);
        const Cue event=transition(before,after);
        if(expected!=Cue::Count) assert(event==expected);
        assert(transition(after,after)==Cue::Quiet);
        ++heard[int(event)];
        before=after;
        return event;
    };
    g.cfg=Build{site,0,2,site==Site::Balcony?2:4};
    g.budgetCents=largeBudget;
    g.plan(false); check(Cue::Tap);
    assert(g.reviewOrder()); check(Cue::Tap);
    assert(g.approveOrder()); check(Cue::Stamp);
    g.tick(freightSeconds); check(Cue::Brake);
    for(int i=0;i<4;++i)
    {
        assert(g.openBox()); check(Cue::Carton);
        assert(!g.openBox()); check(Cue::Quiet);
        g.tick(boxSeconds); check(Cue::Quiet);
    }
    assert(g.beginInstallation()); check(Cue::Tap);
    for(int i=0;i<500 && !g.live();++i)
    {
        if(g.meterPending())
        {
            if(g.smartPage==3) { assert(!g.meterAction(2)); check(Cue::Reject); }
            assert(g.meterAction(1)); check(Cue::Tap);
        }
        else if(g.acView())
        {
            ACInput input;
            input.direction=1;
            for(int j=0;j<90 && !g.ac.seated();++j)
            {
                assert(!g.operateAC(1./60.,input));
                check(g.ac.seated()?Cue::Plug:Cue::Quiet);
            }
            assert(g.ac.seated());
            for(int j=0;j<110 && !g.live();++j)
            {
                g.operateAC(1./60.,{});
                check(g.live()?Cue::Relay:Cue::Quiet);
            }
            assert(g.live());
        }
        else if(g.step==Step::Climb) { g.climb(1.); check(Cue::Foot); }
        else if(g.step==Step::Rising) { g.tick(3.5); check(Cue::Seat); }
        else if(g.fastening())
        {
            if(g.wallTravel>0.) { g.tick(1.); check(Cue::Quiet); }
            if(!g.driver) { g.tool(); check(Cue::Tap); }
            assert(g.use(true,.10,true)==Result::Ok);
            check(g.step==Step::Bolts || g.step==Step::WallAnchor?Cue::Drill:Cue::Ratchet);
            assert(g.use(true,.10,false)==Result::Ok); check(Cue::Quiet);
            assert(g.use(true,2.50,false)==Result::Ok); check(Cue::Lock);
        }
        else if(g.step==Step::Link && g.links==g.cfg.count)
        {
            assert(g.use(true,.01,true)==Result::Ok); check(Cue::Quiet);
            g.tick(.85); check(Cue::Quiet);
            g.tick(.1); check(Cue::Plug);
        }
        else
        {
            if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            assert(g.use(true,1.,true)==Result::Ok);
            assert(check()!=Cue::Quiet);
        }
    }
    assert(g.step==Step::Monitor);
    assert(g.reply(g.requiredReply())==Result::Ok); check(Cue::Relay);
    assert(g.finished());
}

void audioControls()
{
    // Missing RadioEnabled on an older preferences file keeps the default.
    solarsettings::Preferences prefs;
    assert(prefs.startRadio(false,false) && prefs.radioVolume==30);
    assert(!prefs.startRadio(true,false) && !prefs.startRadio(false,true));
    assert(gain(prefs.mainVolume,prefs.radioVolume)>0.f);
    prefs.radioVolume=0;
    assert(gain(prefs.mainVolume,prefs.radioVolume)==0.f);
    prefs.mainVolume=0;
    prefs.radioVolume=47;
    assert(gain(prefs.mainVolume,prefs.radioVolume)==0.f);
    prefs.mainVolume=89;
    const auto enabled=prefs;
    prefs.radioEnabled=false;
    assert(prefs!=enabled && !prefs.startRadio(false,false));
    const auto restored=prefs;
    assert(restored.radioVolume==47 && restored.mainVolume==89 && !restored.startRadio(false,false));
    prefs.radioEnabled=true;
    assert(prefs==enabled && prefs.startRadio(false,false));
    std::puts("OK radio startup, silent automation, independent pause and volume");
    Game g;
    Frame a(g),b(g);
    a.settings=b.settings=true; a.master=b.master=100;
    b.volumeDrag=true; b.master=35;
    assert(transition(a,b)==Cue::Quiet);
    a=b; b.volumeDrag=false;
    assert(transition(a,b)==Cue::Tap);
    a=b; ++b.boxes; ++b.links;
    assert(transition(a,b)==Cue::Quiet);
    a.settings=b.settings=false;
    a.paused=b.paused=true;
    assert(transition(a,b)==Cue::Quiet);
    for(int main=-1;main<=101;++main) for(int channel=-1;channel<=101;++channel)
    {
        const float value=gain(main,channel);
        assert(value>=0.f && value<=1.f);
        if(main<=0 || channel<=0) assert(value==0.f);
    }
    static_assert(gain(100,30)==.30f && gain(25,60)==.15f && gain(100,100)==1.f);
}

void actionFeedback()
{
    Game g;
    auto verify=[](const Frame& a,const Frame& b,Cue expected)
    {
        assert(transition(a,b)==expected && transition(b,b)==Cue::Quiet);
        ++heard[int(expected)];
    };
    for(int id:Career::catalogue)
    {
        Career p;
        Frame a(g),b(g);
        a.wallet=b.wallet=true;
        a.coins=p.coins=p.cost(id);
        assert(p.purchase(id));
        b.coins=p.coins; b.tools=p.tools; b.notice=3.f;
        verify(a,b,Cue::Unlock);
        assert(!p.purchase(id));
        verify(b,b,Cue::Quiet);
        b.tools=0; b.coins=a.coins;
        verify(a,b,Cue::Reject);
    }
    Frame a(g),b(g);
    b.coins=12; b.front=1; verify(a,b,Cue::Credit);
    a=b; b.coins=0; verify(a,b,Cue::Quiet);
    a=b; b.placement=Cue::Reject; verify(a,b,Cue::Reject);
    b.placement=Cue::Seat; verify(a,b,Cue::Seat);
    b=a; a.drag=true; a.blocked=true; verify(a,b,Cue::Reject);
    a.blocked=false; verify(a,b,Cue::Seat);
    assert(allow(Cue::Tap,Cue::Unlock,.001,true));
    assert(allow(Cue::Foot,Cue::Plug,.001,true));
    assert(!allow(Cue::Credit,Cue::Tap,.10,true));
    assert(!allow(Cue::Reject,Cue::Reject,.25,false));
    assert(allow(Cue::Reject,Cue::Reject,.27,false));
    assert(!allow(Cue::Tap,Cue::Tap,.08,false));
    assert(allow(Cue::Tap,Cue::Tap,.10,false));
    for(int i=1;i<int(Cue::Count);++i)
    {
        const auto cue=Cue(i);
        assert(allow(Cue::Quiet,cue,0.,false));
        assert(!allow(cue,cue,.01,false));
        assert(!allow(cue,cue,.31,true));
        assert(allow(cue,cue,.31,false));
        assert(!allow(cue,Cue::Quiet,1.,false));
    }
    std::printf("OK %d shop unlocks, placement and credit outcomes, %d onset checks, 10609 gain pairs\n",
        int(Career::goods),(int(Cue::Count)-1)*5+7);
}
}

int main()
{
    audioControls();
    actionFeedback();
    for(Site site:{Site::Tile,Site::Flat,Site::Balcony,Site::Wall}) build(site);
    int bytes=0;
    for(int i=1;i<int(Cue::Count);++i)
    {
        const auto pcm=synth(Cue(i));
        assert(heard[i]>0 && !pcm.empty() && pcm.size()<=rate*3/10);
        assert(pcm.front()==0 && pcm.back()==0);
        double energy=0.;
        int peak=0;
        for(auto v:pcm) { energy+=double(v)*v; peak=std::max(peak,std::abs(int(v))); }
        const double rms=std::sqrt(energy/pcm.size())/32767.;
        assert(peak<7500 && peak>=3000 && rms>.003 && rms<.08);
        bytes+=int(pcm.size()*sizeof(std::int16_t));
        std::printf("%-10s %3d ms peak %.3f rms %.3f actions %d\n",effects[i].name,effects[i].ms,peak/32767.,rms,heard[i]);
    }
    assert(bytes<200*1024);
    std::printf("OK 4 completed installs, %d effects, %d PCM bytes, %d silent transitions\n",int(Cue::Count)-1,bytes,heard[0]);
}
