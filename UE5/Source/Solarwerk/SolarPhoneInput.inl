#pragma once

// Shared by the completed year's preview and the ongoing household. The
// caller owns navigation between game views and advances exactly one clock.
namespace solarphone
{
inline Destination input(State& ui,solar::Game& g,solar::Life* l,APlayerController* pc)
{
    const auto press=[&](FKey key){return pc->WasInputKeyJustPressed(key);};
    float x=0.f,y=0.f;
    const bool pointed=solarrun::Pointer(pc,x,y);
    const bool click=pointed && press(EKeys::LeftMouseButton);
    auto& power=ui.power;
    const bool adjustable=ui.page==1 && (l?canAdjust(g,*l):g.finished() && g.cfg.totalStorage()>0.);
    if(power.visible)
    {
        const auto hit=[&](Area button){return click && button.hit(x,y);};
        if(!adjustable || press(EKeys::Escape) || press(EKeys::BackSpace) || hit(powerCancel) ||
            (click && solarfront::appBack.hit(x,y)))
        {
            power={};
            return Destination::Stay;
        }
        if(click && solarfront::dismiss.hit(x,y)) { power={}; return Destination::Close; }
        if(hit(powerApply) || press(EKeys::Enter)) { power.apply(g,l); return Destination::Stay; }
        if(hit(powerReset)) { power.defaults(); return Destination::Stay; }
        if(click)
        {
            for(int i=0;i<3;++i) if(hit(nav(i))) { ui.select(i); return Destination::Stay; }
            if(hit(status)) { ui.select(2); return Destination::Stay; }
            power.held=-1;
            if(g.cfg.powerDock() && hit(powerDock)) { power.focus=2; power.dock=!power.dock; }
            for(int i=0;i<2;++i)
            {
                const auto track=powerTrack(i);
                // Include the outer half of each thumb at the end stops.
                if(Area{track.x-12,track.y,track.w+24,track.h}.hit(x,y)) power.held=power.focus=i;
            }
        }
        if(!click && !pc->IsInputKeyDown(EKeys::LeftMouseButton)) power.held=-1;
        if(power.held>=0)
        {
            if(pointed) power.point(g.cfg,x);
            return Destination::Stay;
        }
        const int count=g.cfg.powerDock()?3:2;
        const int row=int(press(EKeys::Down) || press(EKeys::Tab))-int(press(EKeys::Up));
        if(row) power.focus=(power.focus+count+row)%count;
        const int dir=int(press(EKeys::Right))-int(press(EKeys::Left));
        if(dir) power.step(g.cfg,dir,pc->IsInputKeyDown(EKeys::LeftShift)?100:1);
        return Destination::Stay;
    }
    if(adjustable && (press(EKeys::Four) || (click && powerButton.hit(x,y))))
    {
        ui.drag=ui.scrub=false;
        power.open(g.cfg);
        return Destination::Stay;
    }
    if(press(EKeys::Escape) || press(EKeys::BackSpace) || press(EKeys::Tab) || (!l && press(EKeys::A)) ||
       (click && (solarfront::dismiss.hit(x,y) || solarfront::appBack.hit(x,y)))) return Destination::Close;
    if(press(EKeys::M)) return l?Destination::Service:Destination::Sun;
    if(!l && press(EKeys::S)) return Destination::Start;
    const auto dest=ui.pointer(g,l,click,pointed && pc->IsInputKeyDown(EKeys::LeftMouseButton),
                               x,y,solarfront::appClock,solarfront::policy.hit(x,y));
    if(click || ui.drag || ui.scrub || ui.trend.active()) return dest;
    if(press(EKeys::One)) ui.select(0);
    else if(press(EKeys::Two)) ui.select(1);
    else if(press(EKeys::Three)) ui.select(2);
    else if(press(EKeys::Enter)) return ui.activate(g,l);
    else if(ui.compareGrid)
    {
        if(press(EKeys::PageUp) || press(EKeys::PageDown)) ui.editEnd=!ui.editEnd;
        const int dir=int(press(EKeys::Right))-int(press(EKeys::Left));
        if(dir) ui.adjustHour(dir);
        if(press(EKeys::K) && l) l->running=!l->running;
    }
    else if(press(EKeys::C))
    {
        ui.select(1);
        const auto mode=l?g.settledPolicy:g.meter.policy;
        ui.setMode(g,l,(int(mode)+1)%3);
    }
    else if(press(EKeys::K))
    {
        if(l) l->running=!l->running;
        else g.review.play();
    }
    else if(press(EKeys::N))
    {
        if(l) l->rate=(l->rate+1)%solar::Life::speedCount;
        else g.review.rate=(g.review.rate+1)%solar::Review::rateCount;
    }
    else if(l)
    {
        if(ui.page==1)
        {
            const int dir=int(press(EKeys::Right))-int(press(EKeys::Left));
            if(dir) ui.reserve(g,*l,l->reservePercent+dir);
            if(press(EKeys::B) && canBackup(g,*l)) l->toggleBackup();
        }
        if(!ui.page)
        {
            const int dir=int(press(EKeys::Right))-int(press(EKeys::Left));
            if(dir) { ui.period=(ui.period+dir+4)%4; ui.lastDay=-1; }
            else if(press(EKeys::PageUp)) ui.turnHistory(*l,-1);
            else if(press(EKeys::PageDown)) ui.turnHistory(*l,1);
        }
    }
    else
    {
        auto& clock=g.review;
        const int move=int(press(EKeys::L) || press(EKeys::Right))-int(press(EKeys::J) || press(EKeys::Left));
        if(move) clock.scrub(move*(pc->IsInputKeyDown(EKeys::LeftShift)?4:1));
        if(press(EKeys::PageUp)) clock.month=(clock.month+1)%12;
        if(press(EKeys::PageDown)) clock.month=(clock.month+11)%12;
    }
    return Destination::Stay;
}
}
