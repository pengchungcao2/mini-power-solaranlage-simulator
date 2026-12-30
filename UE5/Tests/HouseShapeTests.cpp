// Outline handles of the house editor (SolarHouseShape.h): plan edges, the
// pitch rail and the knobs of the 3D view. The first half checks the
// arithmetic alone. The second half pulls the handles through the runtime
// input and drawing code with the stand-ins of HouseEditorTests.cpp, which
// also assert that no label or control of the page overlaps another.
//
//   clang++ -std=c++20 -O1 -o HouseShapeTests HouseShapeTests.cpp && ./HouseShapeTests
#define main houseEditorMain
#include "HouseEditorTests.cpp"
#undef main

namespace houseshape
{
using namespace housefixture;
using solar::ShellDrag;
using solar::ShellPlan;
using solar::ShellKnob;
using Grip=ShellDrag::Grip;
static int pulls=0,faces=0;
static bool same(double a,double b) { return std::abs(a-b)<1.e-6; }

// Every step a handle offers can be reached by pointing at its outline.
static void arithmetic(const solar::Build& b,solar::Face face)
{
    const ShellPlan plan(b,face);
    ++faces;
    for(Grip grip:{Grip::Left,Grip::Right,Grip::Top,Grip::Bottom,Grip::Pitch,Grip::Heading})
    {
        const auto mark=plan.mark(grip,b.roofAngle),grab=plan.grab(grip,b.roofAngle);
        if(!plan.offers(grip)) { assert(plan.at(mark.midX(),mark.midY(),b.roofAngle)!=grip); continue; }
        // Inside the plan card, clear of the tool column on the left.
        assert(grab.x>=512.f && grab.x+grab.w<=1404.f && grab.y>=(grip==Grip::Heading?108.f:150.f) && grab.y+grab.h<=660.f);
        assert(plan.at(mark.midX(),mark.midY(),b.roofAngle)==grip);
        ShellDrag s;
        plan.begin(s,b,grip);
        assert(s.active() && !s.solid() && !solar::shellChanged(b,s));
        if(grip==Grip::Heading)
        {
            // The bead on the dial is where north is drawn; pointing there sets it.
            for(int heading:{0,5,90,185,355,37})
            {
                float dx=0.f,dy=0.f;
                ShellPlan::north(heading,dx,dy);
                ShellPlan::pull(s,ShellPlan::dialX+17.f*dx,ShellPlan::dialY+17.f*dy,heading%5!=0);
                assert(s.heading==heading);
                solar::Build trial;
                solar::HouseEditor editor;
                editor.active=true; editor.face=face;
                (void)solar::shellCheck(b,editor,s,trial);
                assert(trial.headingDeg==heading && trial.widthStep==b.widthStep);
                ++pulls;
            }
            // At the hub there is no direction to read.
            ShellPlan::pull(s,ShellPlan::dialX+2.f,ShellPlan::dialY-1.f);
            assert(s.heading==37);
            continue;
        }
        if(grip==Grip::Pitch)
        {
            for(int angle=ShellPlan::minPitch;angle<=ShellPlan::maxPitch;angle+=ShellPlan::pitchStep)
            {
                ShellPlan::pull(s,ShellPlan::railX,ShellPlan::railY(angle)+2.f);
                assert(s.pitch==angle);
                const auto ghost=ShellPlan::ghost(s);
                assert(same(ghost.tall,(plan.map.area.hi-plan.map.area.lo)/std::cos(angle*solar::rad)));
                assert(same(ghost.wide,2.*plan.map.area.side));
                ++pulls;
            }
            ShellPlan::pull(s,0.f,0.f); assert(s.pitch==ShellPlan::maxPitch);
            ShellPlan::pull(s,0.f,809.f); assert(s.pitch==ShellPlan::minPitch);
            continue;
        }
        const bool wide=grip==Grip::Left || grip==Grip::Right;
        assert(s.count>=2 && s.count<=ShellDrag::reaches);
        const double half=(s.from.hi-s.from.lo)*s.scale/(2.*s.cosine);
        for(int i=0;i<s.count;++i)
        {
            const float px=float(ShellPlan::centreX+(grip==Grip::Left?-1.:1.)*s.reach[i]*s.scale);
            const float py=float(grip==Grip::Top?ShellPlan::centreY+half-s.reach[i]*s.scale/s.cosine:
                ShellPlan::centreY-half+s.reach[i]*s.scale/s.cosine);
            ShellPlan::pull(s,wide?px:ShellPlan::centreX,wide?ShellPlan::centreY:py);
            const int got=wide?s.width:s.along==ShellDrag::Along::Depth?s.depth:s.height;
            assert(got>=s.first && got<s.first+s.count && std::abs(s.reach[got-s.first]-s.reach[i])<.02);
            const auto ghost=ShellPlan::ghost(s);
            if(wide) assert(same(ghost.wide,2.*s.reach[got-s.first]) && std::abs(ghost.right-ghost.left-ghost.wide*s.scale)<.01);
            else
            {
                assert(same(ghost.tall,s.reach[got-s.first]/s.cosine));
                // The edge opposite the handle does not move.
                assert(std::abs((grip==Grip::Top?ghost.bottom:ghost.top)-(ShellPlan::centreY+(grip==Grip::Top?half:-half)))<.01);
            }
            ++pulls;
        }
        // One step of the house is 10 cm on each side or 20 cm of depth.
        if(wide && s.count>1) assert(same(s.reach[1]-s.reach[0],solar::Build::sizeStep*.5));
        // Far outside the frame the proposal stays within the offered steps.
        ShellPlan::pull(s,wide?(grip==Grip::Left?-4000.f:4000.f):ShellPlan::centreX,wide?ShellPlan::centreY:(grip==Grip::Top?-4000.f:4000.f));
        const int far=wide?s.width:s.along==ShellDrag::Along::Depth?s.depth:s.height;
        assert(far>=s.first && far<s.first+s.count);
        solar::Build trial;
        solar::HouseEditor editor;
        editor.active=true; editor.face=face;
        (void)solar::shellCheck(b,editor,s,trial);
        assert(trial.widthStep==s.width && trial.depthStep==s.depth && trial.heightStep==s.height);
    }
}

// A knob follows the pointer along its own screen axis only.
static void knobs(const solar::Build& b)
{
    for(int k=0;k<ShellDrag::knobs;++k)
    {
        const auto knob=ShellKnob::of(b,k);
        ShellDrag s;
        s.view[k]={800.f,400.f,30.f,-12.f,true};
        ShellKnob::begin(s,b,k,800.f,400.f);
        if(!knob.offered) { assert(!s.active()); continue; }
        assert(s.active() && s.solid() && !solar::shellChanged(b,s) && same(ShellKnob::offset(s),0.));
        // Across the axis nothing moves.
        ShellKnob::pull(s,b,800.f+12.f,400.f+30.f);
        assert(!solar::shellChanged(b,s));
        const auto h=b.house();
        if(k==4)
        {
            // Raising the ridge by the rise of 5 degrees more gives 5 degrees more.
            const int target=std::min(ShellPlan::maxPitch,b.roofAngle+5);
            const double cm=s.run*std::tan(target*solar::rad)-s.rise;
            ShellKnob::pull(s,b,800.f+float(30.*cm*.01),400.f-float(12.*cm*.01));
            assert(s.pitch==target && std::abs(ShellKnob::offset(s)-cm)<.01);
            assert(same(s.run,h.ridge()-h.left) && same(s.rise,h.roofZ(h.ridge())-h.edgeZ));
        }
        else for(int steps:{1,3,-1})
        {
            const double cm=steps*ShellKnob::unit(k);
            ShellKnob::pull(s,b,800.f+float(30.*cm*.01),400.f-float(12.*cm*.01));
            const int now=k<2?s.width:k==2?s.depth:s.height,was=k<2?b.widthStep:k==2?b.depthStep:b.heightStep;
            const int lo=k<2?b.minWidthStep():k==2?b.minDepthStep():ShellPlan::minHeight;
            const int hi=k<2?b.widthLimit():k==2?b.depthLimit():ShellPlan::maxHeight;
            assert(now==std::clamp(was+steps,lo,hi));
            solar::Build trial;
            solar::HouseEditor editor;
            editor.active=true;
            if(solar::shellCheck(b,editor,s,trial)==ShellDrag::Check::OK && now==was+steps)
            {
                // The model moves by what the knob showed.
                const auto t=trial.house();
                if(k<2) assert(same(t.halfWidth-h.halfWidth,cm));
                if(k==2) assert(same((t.back-t.front)-(h.back-h.front),cm));
                if(k==3) assert(same(t.edgeZ-h.edgeZ,cm));
            }
            ++pulls;
        }
        // An axis that points at the camera cannot be pulled.
        s.view[k].dx=1.f; s.view[k].dy=.5f;
        const auto before=s.key();
        ShellKnob::pull(s,b,1200.f,100.f);
        if(k!=4) assert(s.key()==before || std::abs(ShellKnob::travel(s,1200.f,100.f))<1.e-9);
    }
}

// Through the pointer: a pull is one validated step in the history.
static void throughThePointer(int style)
{
    begin(style);
    auto& b=editorBuild;
    const auto face=e.face;
    {
        const ShellPlan plan(b,face);
        for(Grip grip:{Grip::Left,Grip::Right,Grip::Top,Grip::Bottom,Grip::Pitch,Grip::Heading}) if(plan.offers(grip))
        {
            // Pointing at a handle shows its readout and changes nothing.
            const auto mark=plan.mark(grip,b.roofAngle);
            const auto history=e.tools.past.size();
            input(mark.midX(),mark.midY(),EKeys::None);
            assert(!e.shell.active() && e.tools.past.size()==history);
            assert(ui.shows(grip==Grip::Heading?L"Ausrichtung":grip==Grip::Pitch?L"Dachneigung":grip==Grip::Left || grip==Grip::Right?L"Hausbreite":
                plan.along==ShellDrag::Along::Depth?L"Haustiefe":L"Traufhöhe"));
            // A press and release without travel is not an edit.
            if(grip!=Grip::Pitch)
            {
                drag(mark.midX(),mark.midY(),mark.midX(),mark.midY());
                assert(!e.shell.active() && e.tools.past.size()==history);
            }
        }
    }
    const ShellPlan plan(b,face);
    if(plan.sides)
    {
        const int was=b.widthStep;
        const auto history=e.tools.past.size();
        const auto mark=plan.mark(Grip::Right);
        const auto wider=float(ShellPlan::centreX+(plan.map.area.side+20.)*plan.map.scale);
        input(mark.midX(),mark.midY(),EKeys::LeftMouseButton);
        assert(e.shell.active() && e.shell.grip==Grip::Right);
        input(wider,mark.midY(),EKeys::None,true);
        // Held: the house keeps its size, the proposal and readout follow.
        assert(b.widthStep==was && e.shell.width==was+2 && e.shell.check==ShellDrag::Check::OK);
        assert(ui.shows(L"Hausbreite"));
        input(wider,mark.midY(),EKeys::None);
        assert(!e.shell.active() && b.widthStep==was+2 && e.tools.past.size()==history+1 && e.valid(b));
        hit(hp::undo); assert(b.widthStep==was);
        hit(hp::redo); assert(b.widthStep==was+2);
        hit(hp::undo);
        // The arrow field gives the same house as the same pull.
        auto pulled=b; pulled.widthStep=was+2;
        hit(solarfront::homeWidth,1); hit(solarfront::homeWidth,1);
        assert(b.widthStep==was+2 && b.house().halfWidth==pulled.house().halfWidth);
        hit(hp::undo); hit(hp::undo);
        assert(b.widthStep==was);
        // Past the last step the house stops at the limit or stays as it was.
        const ShellPlan again(b,face);
        const auto handle=again.mark(Grip::Left);
        p.NoticeTime=0.f;
        drag(handle.midX(),handle.midY(),0.f,handle.midY());
        assert(!e.shell.active() && e.valid(b));
        assert(b.widthStep==b.widthLimit() || (b.widthStep==was && p.NoticeTime>0.f));
        if(b.widthStep!=was) hit(hp::undo);
        assert(b.widthStep==was);
        ++pulls;
    }
    if(plan.along!=ShellDrag::Along::None)
    {
        const ShellPlan now(b,face);
        const bool deep=now.along==ShellDrag::Along::Depth;
        const int was=deep?b.depthStep:b.heightStep;
        ShellDrag probe;
        now.begin(probe,b,Grip::Top);
        const int index=was-probe.first+1;
        if(index<probe.count)
        {
            const double half=(probe.from.hi-probe.from.lo)*probe.scale/(2.*probe.cosine);
            const auto mark=now.mark(Grip::Top);
            const float y=float(ShellPlan::centreY+half-probe.reach[index]*probe.scale/probe.cosine);
            drag(mark.midX(),mark.midY(),mark.midX(),FMath::Max(1.f,y));
            assert((deep?b.depthStep:b.heightStep)==was+1 || p.NoticeTime>0.f);
            if((deep?b.depthStep:b.heightStep)!=was) { assert(e.valid(b)); hit(hp::undo); }
            assert((deep?b.depthStep:b.heightStep)==was);
            ++pulls;
        }
    }
    if(plan.slope)
    {
        const int was=b.roofAngle,next=was==40?35:40;
        const auto history=e.tools.past.size();
        const auto knob=plan.mark(Grip::Pitch,was);
        drag(knob.midX(),knob.midY(),knob.midX(),ShellPlan::railY(next));
        assert(b.roofAngle==next && e.tools.past.size()==history+1 && e.valid(b));
        hit(hp::undo);
        assert(b.roofAngle==was);
        ++pulls;
    }
    if(plan.compass)
    {
        const int was=b.headingDeg,next=(was+95)%360;
        const auto history=e.tools.past.size();
        float fromX=0.f,fromY=0.f,toX=0.f,toY=0.f;
        ShellPlan::north(was,fromX,fromY);
        ShellPlan::north(next,toX,toY);
        drag(ShellPlan::dialX+19.f*fromX,ShellPlan::dialY+19.f*fromY,ShellPlan::dialX+19.f*toX,ShellPlan::dialY+19.f*toY);
        assert(b.headingDeg==next && e.tools.past.size()==history+1 && e.valid(b));
        hit(hp::undo);
        assert(b.headingDeg==was);
        ++pulls;
    }
    // A roof object against the edge blocks a pull that would cut it off.
    if(plan.sides && e.roofFace())
    {
        hit(solarfront::homeChimney);
        assert(b.items==1 && e.selected==0);
        auto at=e.rect(b,0).at;
        at.v=1.e9;
        e.place(b,at);
        assert(e.valid(b));
        const int was=b.widthStep;
        const ShellPlan tight(b,face);
        ShellDrag probe;
        tight.begin(probe,b,Grip::Right);
        const auto mark=tight.mark(Grip::Right);
        p.NoticeTime=0.f;
        drag(mark.midX(),mark.midY(),float(ShellPlan::centreX+probe.reach[0]*probe.scale),mark.midY());
        if(was>b.minWidthStep()) assert(b.widthStep==was && p.NoticeTime>0.f && b.items==1);
        ++pulls;
    }
    // Knobs of the 3D view. The engine projects them; here they are placed.
    hit(hp::tab(1));
    assert(e.page==1 && ui.shows(L"Punkte am Haus ziehen"));
    for(int k=0;k<ShellDrag::knobs;++k)
        e.shell.view[k]={700.f+110.f*k,300.f+40.f*k,k<3?36.f:0.f,k<3?9.f:-34.f,ShellKnob::of(b,k).offered};
    for(int k=0;k<ShellDrag::knobs;++k)
    {
        const auto spot=e.shell.view[k];
        if(!spot.shown) continue;
        input(spot.x+3,spot.y-2,EKeys::None);
        assert(ui.shows(k<2?L"Hausbreite":k==2?L"Haustiefe":k==3?L"Traufhöhe":L"Dachneigung"));
        const int was=k<2?b.widthStep:k==2?b.depthStep:k==3?b.heightStep:b.roofAngle;
        const auto history=e.tools.past.size();
        const double cm=k==4?40.:2.*ShellKnob::unit(k);
        p.NoticeTime=0.f;
        input(spot.x,spot.y,EKeys::LeftMouseButton);
        assert(e.shell.solid() && e.shell.knob==k);
        input(spot.x+float(spot.dx*cm*.01),spot.y+float(spot.dy*cm*.01),EKeys::None,true);
        assert((k<2?b.widthStep:k==2?b.depthStep:k==3?b.heightStep:b.roofAngle)==was);
        input(spot.x+float(spot.dx*cm*.01),spot.y+float(spot.dy*cm*.01),EKeys::None);
        const int now=k<2?b.widthStep:k==2?b.depthStep:k==3?b.heightStep:b.roofAngle;
        assert(!e.shell.active() && e.valid(b));
        if(now!=was)
        {
            assert(e.tools.past.size()==history+1);
            if(k<4) assert(now==was+2);
            else assert(now>was && now%ShellPlan::pitchStep==0);
            hit(hp::undo);
        }
        else assert(p.NoticeTime>0.f || k==4);
        assert((k<2?b.widthStep:k==2?b.depthStep:k==3?b.heightStep:b.roofAngle)==was);
        ++pulls;
    }
    hit(hp::tab(0));
}

static void heldDimensions()
{
    begin(0);
    auto& b=editorBuild;
    const auto area=solarfront::homeDepth;
    const auto x=area.center()-70.f,y=area.mid();
    Pointer mouse{EKeys::LeftMouseButton,true};
    p.config(&mouse,x,y);
    assert(b.depthStep==-1);
    mouse.key=EKeys::None;
    mouse.time=.3f; p.config(&mouse,x,y); assert(b.depthStep==-1);
    mouse.time=.45f; p.config(&mouse,x,y); assert(b.depthStep==-2);
    mouse.time=2.f; p.config(&mouse,x,y); assert(b.depthStep==-7);
    mouse.time=3.f; p.config(&mouse,x+140.f,y);
    mouse.time=4.f; p.config(&mouse,x,y);
    assert(b.depthStep==-7 && e.tools.past.size()==1);
    hit(hp::undo);
    assert(b.depthStep==0);
    mouse={EKeys::LeftMouseButton,true,0.f,true};
    p.config(&mouse,x,y);
    assert(b.depthStep==-5);
    mouse={EKeys::None,false};
    p.config(&mouse,x,y);
    hit(hp::undo);
    assert(b.depthStep==0);
}
}

int main()
{
    using namespace houseshape;
    for(int site=0;site<int(solar::Site::Park);++site)
    {
        solar::Build b;
        b.assignJob(site);
        solar::HouseEditor editor;
        editor.begin(b);
        for(int width:{b.minWidthStep(),0,b.widthLimit()}) for(int depth:{b.minDepthStep(),0,b.depthLimit()})
        {
            auto sized=b;
            if(!sized.resizeHouse(width,depth)) continue;
            auto face=editor.face;
            for(int turn=0;turn<5;++turn)
            {
                arithmetic(sized,editor.face);
                editor.nextFace(sized,1);
                if(editor.face==face) break;
            }
            knobs(sized);
        }
    }
    for(int style:{0,1,2,4}) throughThePointer(style);
    heldDimensions();
    std::printf("House shape OK: %d faces, %d pulls on plan edges, pitch rail and 3D knobs, limits, blocked edge, undo and redo\n",faces,pulls);
}
