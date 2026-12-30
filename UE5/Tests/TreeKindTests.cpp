#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

// The kind of a tree in the surroundings editor lives in the thousands of
// Decor::variant. Older saves keep kind 0, the crown radius used for shade
// and the habit height do not depend on the kind, and new objects keep a
// serial below the kind step.
using namespace solar;
int main()
{
    static_assert(Decor::beechKind==6 && Decor::oakKind==7);
    assert(Decor::kinds(Item::Maple)==8 && Decor::kinds(Item::Fir)==2 && Decor::kinds(Item::House)==1);
    for(int v=0;v<Decor::kindStep;++v)
    {
        Decor old{Item::Maple,{},v};
        assert(old.kind()==0);
        for(int k=0;k<Decor::kinds(Item::Maple);++k)
        {
            Decor d{Item::Maple,{},v+k*Decor::kindStep};
            assert(d.kind()==k && d.baseHeight()==old.baseHeight() && d.radius()==old.radius() && d.height()==old.height());
            assert(d.variant>=0 && d.variant<=1000000);
        }
    }
    // An unknown kind from a newer file falls back to the habit by height.
    assert((Decor{Item::Maple,{},8*Decor::kindStep+9}).kind()==0);
    assert((Decor{Item::Fir,{},5*Decor::kindStep+3}).kind()==0);
    assert((Decor{Item::House,{},4*Decor::kindStep}).kind()==0);

    Game g;
    auto& e=g.environment;
    e.active=true;
    e.draft=g.cfg;
    const int tree=e.draft.addItem(Item::Maple);
    assert(tree>=0);
    e.selected=tree;
    const auto before=e.draft.decor[tree];
    assert(before.kind()==0);
    int seen=0;
    for(int k=1;k<=Decor::kinds(Item::Maple);++k)
    {
        e.preview=500.;
        assert(g.kindEnvironment(1));
        const auto& d=e.draft.decor[tree];
        assert(d.kind()==k%Decor::kinds(Item::Maple));
        assert(d.at.u==before.at.u && d.at.v==before.at.v && d.scalePct==before.scalePct);
        assert(d.radius()==before.radius() && d.height()==before.height());
        assert(d.variant%Decor::kindStep==before.variant%Decor::kindStep);
        assert(e.draft.itemOK(tree));
        const auto shape=e.draft.spec().shadows.objects.at(tree);
        assert(shape.dx==d.radius() && shape.dy==d.radius() && shape.height==d.height());
        assert(shape.broadleafHalfHeight==Decor::crownHalfHeight(d.kind()));
        if(k<Decor::beechKind) assert(shape.broadleafHalfHeight==.34 && e.preview==500.);
        else assert(e.preview<0.);
        // Off-axis rays avoid the opaque trunk. A low ray sees only the
        // deeper beech canopy. At mid-crown every broadleaf uses the same
        // light transmission coefficient as before.
        const double x=shape.x+.26*shape.dx;
        const auto low=shape.opacity(x,shape.y,shape.z+.30*shape.height,1.,0.,.1);
        assert(low==(d.kind()==Decor::beechKind?.82:0.));
        assert(shape.opacity(x,shape.y,shape.z+.67*shape.height,1.,0.,.1)==.82);
        seen|=1<<d.kind();
    }
    assert(seen==255 && e.draft.decor[tree].kind()==0);
    assert(g.kindEnvironment(-1) && e.draft.decor[tree].kind()==Decor::oakKind);
    assert(g.resizeEnvironment(4,3));
    const auto oak=e.draft.decor[tree];
    assert(g.kindEnvironment(-1) && e.draft.decor[tree].kind()==Decor::beechKind);
    const auto& beech=e.draft.decor[tree];
    assert(beech.height()==oak.height() && beech.radius()==oak.radius() && beech.at.u==oak.at.u && beech.at.v==oak.at.v);
    assert(!g.kindEnvironment(0));
    // A new object next to a named tree keeps a plain serial.
    const int fir=e.draft.addItem(Item::Fir);
    assert(fir>=0 && e.draft.decor[fir].variant<Decor::kindStep && e.draft.decor[fir].kind()==0);
    e.selected=fir;
    assert(g.kindEnvironment(1) && e.draft.decor[fir].kind()==1);
    assert(g.kindEnvironment(1) && e.draft.decor[fir].kind()==0);
    const int house=e.draft.addItem(Item::House);
    if(house>=0)
    {
        e.selected=house;
        assert(!g.kindEnvironment(1) && e.draft.decor[house].variant<Decor::kindStep);
    }
    std::puts("PASS: eight broadleaf and two conifer choices, legacy IDs, editable size, crown shade and preview invalidation");
}
