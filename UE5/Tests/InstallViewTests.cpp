#include "../Source/Solarwerk/SolarInstallView.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
using Mode=InstallView::Mode;
constexpr double eps=1.e-6;
int orbits=0,devices=0,acSamples=0,drags=0,poles=0;
V cross(V a,V b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
ACFrame::Point project(V eye,V forward,double fov,V point)
{
    V right{-forward.y,forward.x,0.};
    right=right*(1./right.size());
    const auto up=cross(forward,right),delta=point-eye;
    const double depth=delta.dot(forward);
    assert(depth>10.);
    const double k=720./std::tan(fov*rad*.5)/depth;
    return {720.+k*delta.dot(right),405.-k*delta.dot(up)};
}
void cameraControls()
{
    Game g;
    g.cfg={Site::Balcony,0,2,2};
    g.start();
    g.paid=true;
    InstallView v;
    auto visit=[&](Step step,Mode expected){
        g.step=step;
        v.enter(InstallView::select(g,false));
        assert(v.mode==expected);
    };
    visit(Step::Assembly,Mode::Walk);
    v.adjust(150.,135.,-1,false);
    assert(v.yaw==0. && v.pitch==0. && v.fov(87.)<87.);
    visit(Step::Receive,Mode::Lift);
    assert(!v.moved());
    v.adjust(150.,130.,-2,false);
    visit(Step::Carry,Mode::Lift);
    visit(Step::Align,Mode::Lift);
    assert(v.yaw>25. && v.pitch>17. && v.lens<1.);
    visit(Step::Clamp,Mode::Walk);
    assert(!v.moved());
    g.detail=true;
    assert(InstallView::select(g,false)==Mode::Off);
    g.detail=false;
    g.cfg.mount=g.cfg.unitAnchor();
    visit(Step::Battery,Mode::Device);
    v.adjust(-44.,27.,1,false);
    visit(Step::Unit,Mode::Device);
    assert(v.moved());
    g.bench.phase=CableBench::Tools;
    assert(InstallView::select(g,false)==Mode::Off);
    visit(Step::Link,Mode::Wire);
    assert(!v.moved());
    v.adjust(-1.e4,1.e4,-100,false);
    assert(v.yaw==-34. && v.pitch==24. && v.fov(49.)>21.);
    v.adjust(0.,0.,0,true);
    assert(!v.moved());
    g.smartPage=4;
    visit(Step::Check,Mode::AC);
    visit(Step::Monitor,Mode::Off);
    g.cfg={Site::Tile,0,2,2};
    g.start();
    visit(Step::Align,Mode::Align);
    const auto before=g.feet;
    g.shiftU=9.;
    v.adjust(135.,-48.,-1,false);
    assert(g.use(true,.01,true)==Result::Adjust);
    assert(g.shiftU==9. && (before-g.feet).size()==0.);
    g.adjust(-9.,0.,0.);
    assert(g.use(true,.01,true)==Result::Ok);
    assert(InstallView::select(g,true)==Mode::Off);
}
void ac()
{
    for(int dx:{-200,-35,0,35,200}) for(int dy:{-200,-35,0,35,200}) for(int wheel:{-5,0,5})
    {
        InstallView v;
        v.enter(Mode::AC);
        v.adjust(dx,dy,wheel,false);
        const ACFrame camera(v);
        if(!v.moved())
        {
            const auto eye=V{0.,0.,6000.}-V{.6,-.8,0.}*acview::distance-V{.8,.6,0.}*acview::offset();
            assert((camera.eye-eye).size()<eps);
        }
        ACMate plug;
        auto prev=0.;
        for(int i=0;i<=100;++i)
        {
            const double t=.01*i;
            const auto grip=project(camera.eye,camera.forward,v.fov(acview::fov),{-acview::gripDistance(t),0.,6000.});
            const auto overlay=camera.project(acview::x(t));
            assert(std::abs(grip.x-overlay.x)<eps && std::abs(grip.y-overlay.y)<eps);
            assert(grip.x>prev && grip.x>200. && grip.x<1200. && grip.y>231. && grip.y<535.);
            prev=grip.x;
            const auto input=camera.input({grip.x,grip.y,true,i==0,i!=100});
            assert(std::abs(input.x-acview::x(t))<eps && std::abs(input.y-405.)<eps);
            plug.advance(.01,input);
            if(!i) assert(plug.dragging && plug.slide==0.);
            if(i<=93) assert(std::abs(plug.slide-t)<eps);
            ++acSamples;
        }
        assert(plug.seated() && !plug.dragging);
        ++drags;
        ACMate miss;
        const auto initial=camera.project(acview::x(0.));
        miss.advance(.03,camera.input({initial.x,initial.y+140.,true,true,true}));
        assert(!miss.dragging && !miss.slide);
    }
}
void clearance()
{
    for(auto site:{Site::Fence,Site::Wall,Site::Flat,Site::Tile,Site::Balcony,Site::Garden})
    {
        Build b{site,0,2,2};
        b.resetPose();
        const auto aim=b.center(0);
        const auto eye=b.balcony()?V{156.,aim.y+166.,b.platform()+184.}:
            V{aim.x-160.,aim.y+33.,b.deck(aim.x-160.)+163.};
        const auto normal=b.normal(0);
        const auto face=b.panelFace(0);
        double freedom=0.;
        for(int x=-5;x<=5;++x) for(int y=-4;y<=4;++y)
        {
            InstallView v;
            v.enter(b.balcony()?Mode::Lift:Mode::Align);
            v.adjust(x*50.,y*50.,-5,false);
            const auto now=v.orbit(b,eye,aim,face,normal);
            assert(std::abs((now-aim).size()-(eye-aim).size())<eps);
            assert((now-aim).dot(normal)*(eye-aim).dot(normal)>=0.);
            if(b.roof()) assert(now.z>=b.house().roofZ(now.x)+16.);
            if(b.balcony()) assert(now.x<=b.house().front-13. && now.x>=13. && now.z>=b.platform()+18.);
            freedom=std::max(freedom,(now-eye).size());
            ++orbits;
        }
        assert(freedom>40.);
    }
}
void equipment()
{
    for(auto face:{Face::Ground,Face::Facade,Face::Terrace,Face::Roof,Face::Rear,Face::EG,Face::OG})
    {
        Build b{face==Face::Terrace?Site::Balcony:Site::Tile,0,2,2};
        b.resetPose();
        const auto bounds=b.limits(face);
        b.mount={face,(bounds.lo+bounds.hi)*.5,0.};
        assert(b.unitAnchor().face==face);
        for(auto mode:{Mode::Device,Mode::Wire})
        {
            const auto view=routing::solixView(b,0,false,false);
            const bool wire=mode==Mode::Wire;
            const auto eye=wire?view.eye:b.unitAt(-111.,-55.,80.);
            const auto aim=wire?routing::solixPort(b,0).seat(b,0,3.):b.unitAt(0.,0.,40.);
            const auto normal=wire?V{0.,1.,0.}:b.unitAt(-1.,0.,0.)-b.unitPos();
            const auto home=b.house();
            double freedom=0.;
            for(int x=-5;x<=5;++x) for(int y=-4;y<=4;++y)
            {
                InstallView v;
                v.enter(mode);
                v.adjust(x*50.,y*50.,-7,false);
                const auto now=v.orbit(b,eye,aim,face,normal);
                assert(std::abs((now-aim).size()-(eye-aim).size())<eps);
                assert((now-aim).dot(normal)*(eye-aim).dot(normal)>0.);
                if(face==Face::Roof || face==Face::Rear)
                    assert(now.z-home.roofZ(now.x)>=std::min(17.,eye.z-home.roofZ(eye.x))-eps);
                if(face==Face::Terrace)
                    assert(now.x>=std::min(13.,eye.x) && now.x<=home.front-13. && now.z>=b.platform()+18.);
                if(Build::indoor(face)) assert(now.z>=b.surface({face,0.,0.}).z+16.);
                if(wire) for(int pole:{-1,1})
                {
                    const auto fwd=(aim-now)*(1./(aim-now).size());
                    const auto pin=project(now,fwd,v.fov(49.),routing::solixPort(b,0).seat(b,pole,3.));
                    assert(pin.x>286. && pin.x<1154. && pin.y>170. && pin.y<617.);
                }
                freedom=std::max(freedom,(now-eye).size());
                ++devices;
            }
            assert(freedom>10.);
        }
    }
}
void branch()
{
    Game g;
    auto& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.panel=0;
    b.count=8;
    b.unit=2;
    b.configureStations();
    g.plan(true);
    assert(b.placeUnit(Face::EG));
    b.optimize(false);
    g.stage=Stage::Work; g.step=Step::Link; g.editing=false;
    assert(InstallView::select(g,false)==Mode::Branch);
    for(int port=0;port<4;++port)
    {
        const auto pair=routing::branchPair(b,port);
        const auto shot=pair.view();
        assert(pair.ways==2);
        for(int x:{-240,-72,0,72,240}) for(int y:{-170,-82,0,82,170}) for(int wheel:{-10,-2,-1,0,10})
        {
            InstallView v;
            v.enter(Mode::Branch);
            v.adjust(x,y,wheel,false);
            const auto aim=v.branchAim(pair);
            const auto eye=v.orbit(b,shot.eye,aim,Face::Roof,pair.normal);
            const auto fwd=(aim-eye)*(1./(aim-eye).size());
            for(double gap:{-1.6,0.,pair.travel,pair.travel+2.7})
            {
                ACFrame::Point tips[4]{};
                int n=0;
                for(int leg:{port,port+4}) for(int pole:{-1,1})
                {
                    const auto px=project(eye,fwd,v.fov(49.),pair.inlet(leg,pole,gap));
                    assert(px.x>286. && px.x<1154. && px.y>170. && px.y<617.);
                    for(int j=0;j<n;++j) assert(std::hypot(tips[j].x-px.x,tips[j].y-px.y)>9.);
                    tips[n++]=px; ++poles;
                }
            }
        }
    }
}
}
int main()
{
    cameraControls(); ac(); clearance(); equipment(); branch();
    std::printf("PASS installation camera: %d panel orbits on 6 sites, %d device/DC orbits on 7 surfaces, %d Y poles, %d AC projections, %d full drags + misses, transitions and reset\n",
        orbits,devices,poles,acSamples,drags);
}
