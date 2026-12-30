#include "../Source/Solarwerk/SolarTreeScale.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace solar;
    using Mode=TreeScale::Mode;
    using Result=TreeScale::Result;
    Game g;
    TreeScale scale;
    auto& e=g.environment;
    e.active=true;
    e.draft=g.cfg;
    const int tree=e.selected=e.draft.addItem(Item::Maple);
    assert(tree>=0);
    auto& d=e.draft.decor[tree];
    const auto original=d;
    const auto fixed=[&]()
    {
        assert(d.at.u==original.at.u && d.at.v==original.at.v && d.at.face==original.at.face);
        assert(d.variant==original.variant && d.item==original.item && e.draft.itemOK(tree));
    };

    e.preview=123.;
    assert(scale.begin(g,true,Mode::Drag,410.));
    assert(scale.update(g,410.,.01)==Result::Idle && e.preview==123.);
    assert(scale.update(g,260.,.01)==Result::Changed && e.preview<0.);
    assert(d.scalePct==200 && d.height()==2.*original.height() && d.radius()==2.*original.radius());
    fixed();
    assert(scale.update(g,560.,.01)==Result::Changed && d.scalePct==Decor::minScale);
    assert(scale.update(g,999.,.01)==Result::Idle);
    assert(scale.update(g,260.,.01)==Result::Changed && d.scalePct==200);
    scale.stop();
    assert(scale.update(g,200.,.2)==Result::Idle && d.scalePct==200);
    assert(scale.undoDraft(g) && d.heightCm==original.heightCm && d.scalePct==original.scalePct);
    assert(!scale.undoDraft(g));
    fixed();

    assert(scale.begin(g,true,Mode::Crown,0.,1));
    assert(scale.update(g,0.,.01)==Result::Changed && d.scalePct==110);
    assert(scale.update(g,0.,.2)==Result::Idle);
    assert(scale.update(g,0.,.2)==Result::Changed && d.scalePct==120);
    for(int i=0;i<60;++i) scale.update(g,0.,.2);
    assert(d.height()==original.height() && d.scalePct==d.maxScale());
    assert(scale.undoDraft(g) && d.scalePct==100);
    assert(scale.begin(g,true,Mode::Height,0.,-1));
    assert(scale.update(g,0.,0.)==Result::Changed && d.height()==original.height()-50.);
    for(int i=0;i<60;++i) scale.update(g,0.,.2);
    assert(d.scalePct==100 && d.height()==d.minHeight());
    assert(scale.undoDraft(g) && d.heightCm==original.heightCm);
    fixed();

    assert(scale.begin(g,true,Mode::Drag,300.));
    d.at.u=99999.;
    assert(scale.update(g,150.,0.)==Result::Blocked && d.scalePct==100 && d.heightCm==original.heightCm);
    d=original;
    e.selected=e.draft.addItem(Item::House);
    assert(e.selected>=0 && !scale.begin(g,true,Mode::Drag,300.));
    g.cancelEnvironment();
    g.editing=g.landscaping=true;
    g.prop=g.cfg.addItem(Item::Fir);
    assert(g.prop>=0);
    const auto before=g.cfg.decor[g.prop];
    assert(scale.begin(g,false,Mode::Both,0.,1));
    for(int i=0;i<42;++i) scale.update(g,0.,.2);
    assert(g.cfg.decor[g.prop].scalePct>100 && g.cfg.decor[g.prop].height()<=before.maxHeight());
    g.undo();
    assert(g.cfg.decor[g.prop].scalePct==before.scalePct && g.cfg.decor[g.prop].heightCm==before.heightCm);
    std::puts("PASS: fixed anchor, proportional drag, release, limits, button hold, collision, one undo per gesture.");
}
