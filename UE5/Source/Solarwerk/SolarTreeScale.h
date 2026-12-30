#pragma once
#include "SolarModel.h"

namespace solar
{
// Transient mouse/keyboard state. A gesture has one fixed reference tree,
// even if movement is clamped for a while or the pointer reverses direction.
struct TreeScale
{
    enum class Mode { None, Drag, Both, Crown, Height };
    enum class Result { Idle, Changed, Blocked, Limit };
    Mode mode=Mode::None;
    int index=-1, direction=0, ticks=0;
    bool live=false,changed=false;
    double startY=0.,elapsed=0.;
    Decor start{};
    int undoIndex=-1;
    Decor prior{};

    bool active() const { return mode!=Mode::None; }
    void stop() { mode=Mode::None; }
    bool begin(const Game& g,bool draft,Mode action,double y,int sign=0)
    {
        stop();
        const auto& b=draft?g.environment.draft:g.cfg;
        index=draft?g.environment.selected:g.prop;
        if((draft?!g.environment.editable():!g.editing || !g.landscaping) ||
           index<0 || index>=b.items || !b.decor[index].tree()) return false;
        start=b.decor[index];
        mode=action; live=draft; startY=y; direction=sign;
        ticks=0; elapsed=0.; changed=false;
        return true;
    }

    Result update(Game& g,double y,double dt)
    {
        if(!active()) return Result::Idle;
        auto& e=g.environment;
        auto& b=live?e.draft:g.cfg;
        if(index<0 || index>=b.items || !b.decor[index].tree() ||
           (live?(!e.editable() || e.selected!=index):(!g.editing || !g.landscaping || g.prop!=index)))
        { stop(); return Result::Idle; }
        auto& d=b.decor[index];
        const auto old=d;
        int target=start.scalePct;
        if(mode==Mode::Drag)
        {
            // Moving one quarter of the logical viewport doubles the size.
            const double factor=std::exp2(std::clamp((startY-y)/150.,-3.,3.));
            target=int(std::lround(start.scalePct*factor));
        }
        else
        {
            // One click immediately, then repeat after the initial hold.
            if(ticks) elapsed+=std::clamp(dt,0.,.25);
            const int count=elapsed<.35?1:2+int((elapsed-.35)/.09);
            if(count<=ticks) return Result::Idle;
            ticks=count;
            target+=direction*10*std::min(count,48);
        }
        if(mode==Mode::Height)
            d.heightCm=std::clamp(start.height()+direction*50.*std::min(ticks,64),d.minHeight(),d.maxHeight());
        else if(mode==Mode::Crown)
            d.scalePct=std::clamp(target,Decor::minScale,d.maxScale());
        else
        {
            const double cm=start.height()/start.scalePct;
            const int lo=std::max(Decor::minScale,int(std::ceil(d.minHeight()/cm-1.e-8)));
            const int hi=std::min(d.maxScale(),int(std::floor(d.maxHeight()/cm+1.e-8)));
            d.scalePct=std::clamp(target,lo,hi);
            d.heightCm=d.scalePct==start.scalePct?start.heightCm:
                std::clamp(cm*d.scalePct,d.minHeight(),d.maxHeight());
        }
        const auto next=d;
        const bool ok=b.itemOK(index);
        d=old;
        if(!ok) return Result::Blocked;
        if(old.scalePct==next.scalePct && old.height()==next.height())
            return mode==Mode::Drag?Result::Idle:Result::Limit;
        if(!changed)
        {
            if(live) { undoIndex=index; prior=start; }
            else g.snapshot();
            changed=true;
        }
        d=next;
        if(live) e.preview=-1.;
        return Result::Changed;
    }

    bool undoDraft(Game& g)
    {
        stop();
        auto& e=g.environment;
        if(!e.active || undoIndex<0 || undoIndex>=e.draft.items) return false;
        auto& d=e.draft.decor[undoIndex];
        if(d.item!=prior.item || d.variant!=prior.variant) return false;
        const auto old=d;
        d.scalePct=prior.scalePct;
        d.heightCm=prior.heightCm;
        if(!e.draft.itemOK(undoIndex)) { d=old; return false; }
        e.selected=undoIndex;
        undoIndex=-1;
        e.preview=-1.;
        return true;
    }
};
}
