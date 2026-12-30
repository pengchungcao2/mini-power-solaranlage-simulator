#include "../Source/Solarwerk/SolarEnergy.h"
#include <cassert>
#include <chrono>
#include <cstdio>

using namespace solar::energy;
using Field=ShadowField;

static double reference(const Field& f,Sun sun,int steps)
{
    // Independent of the polygon projections, bounding boxes and adaptive
    // sampling. Trace a fine regular grid against every individual solid.
    const auto& p=f.panels[0];
    const double sx=-sun.south*f.c-sun.west*f.s,sy=sun.south*f.s-sun.west*f.c;
    double sum=0.;
    for(int a=0;a<steps;++a) for(int b=0;b<steps;++b)
    {
        const double u=5.*((a+.5)/steps-.5),v=5.*((b+.5)/steps-.5);
        const double x=p.x+p.ux*u+p.vx*v,y=p.y+p.uy*u+p.vy*v,z=p.z+p.uz*u;
        double transmission=1.;
        for(const auto& q:f.objects) transmission*=1.-q.opacity(x,y,z,sx,sy,sun.up);
        sum+=1.-transmission;
    }
    return sum/(steps*steps);
}

static double checked(const Field& f,Sun sun)
{
    unsigned char patch[25]{},separate[25]{};
    const double area=f.cover(0,sun,patch);
    assert(area>=0. && area<=1. && area==f.cover(0,sun));
    f.cells(0,sun,separate);
    double sum=0.;
    for(int j=0;j<25;++j)
    {
        assert(patch[j]==separate[j]);
        sum+=patch[j];
    }
    assert(std::abs(sum/(25.*255.)-area)<=.5/255.+1.e-10);
    return area;
}

static void exactEdges()
{
    const Sun overhead{1.,0.,0.};
    Field f;
    f.panels={{0.,0.,0.,20.,0.,0.,0.,20.}};
    f.items=1;
    f.objects={{3,60.,0.,10.,15.,70.,100.,0.,0.}};
    // The last five cm of glass are outside all old sample centres.
    assert(reference(f,overhead,5)==0.);
    for(int j=0;j<=30;++j)
    {
        f.objects[0].x=65.-j;
        assert(std::abs(checked(f,overhead)-j/100.)<1.e-10);
    }
    f.objects[0].x=60.;
    f.panels.push_back({50.,0.,3.,2.,0.,0.,0.,20.});
    assert(std::abs(checked(f,overhead)-.05)<1.e-10); // coincident edge
    f.panels[1].x=-50.;
    assert(std::abs(checked(f,overhead)-.1)<1.e-10);
    // A panel behind the back glass can shade a rear-incident ray.
    f.objects.clear(); f.items=0;
    f.panels={{0.,0.,0.,0.,0.,20.,0.,20.},{10.,0.,0.,0.,0.,20.,0.,20.}};
    assert(std::abs(checked(f,{.6,-.8,0.})-.925)<1.e-10);
    assert(checked(f,{.6,.8,0.})==0.);
}

static void canopy()
{
    Field f;
    const Sun overhead{1.,0.,0.};
    f.panels={{0.,0.,0.,20.,0.,0.,0.,20.}};
    f.items=1;
    f.objects={{0,0.,0.,1.,200.,200.,400.,0.,0.}};
    // Leaf transmission is not allowed through the trunk, even if the ray
    // hits both. The trunk footprint is 20 x 20 on a 100 x 100 receiver.
    assert(f.objects[0].opacity(0.,0.,0.,0.,0.,1.)==1.);
    assert(std::abs(checked(f,overhead)-(.04+.96*.82))<1.e-10);
    f.objects[0].x=80.;
    assert(std::abs(checked(f,overhead)-.82)<1.e-10);
    f.items=2;
    f.objects.push_back(f.objects[0]);
    assert(std::abs(checked(f,overhead)-.82)<1.e-10);
    f.objects[1].x=-80.;
    assert(std::abs(checked(f,overhead)-(1.-.18*.18))<1.e-10);
    f.objects[1].kind=1;
    assert(std::abs(checked(f,overhead)-(1.-.18*.10))<1.e-10);
}

static void sweep()
{
    Field f;
    f.panels={{20.,15.,120.,20.,0.,12.,0.,36.}};
    f.c=std::cos(.55); f.s=std::sin(.55);
    int seen=0;
    double coarseError=0.,areaError=0.,worst=0.;
    for(int k=0;k<30;++k)
    {
        const double angle=(k-15)*.086;
        const double up=.067+.11*(k%8),r=std::sqrt(1.-up*up);
        const Sun sun{up,r*std::cos(angle),r*std::sin(angle)};
        const double x=20.+300.*(-sun.south*f.c-sun.west*f.s);
        const double y=15.+300.*(sun.south*f.s-sun.west*f.c);
        f.objects={{k%5,x+27.,y-46.,120.+up*300.-97.,69.,63.,164.,122.,k%5==4?.7:0.},
                   {3,x-26.,y+45.,120.+up*300.-32.,17.,15.,69.,0.,0.}};
        f.items=2;
        const double target=reference(f,sun,400);
        const double old=reference(f,sun,5),now=checked(f,sun);
        const double error=std::abs(now-target);
        if(target>.01 && target<.99) ++seen;
        coarseError+=std::abs(old-target);
        areaError+=error;
        worst=std::max(worst,error);
    }
    std::printf("30 projected scenes vs 400x400 rays: coarse MAE %.4f pp, projected MAE %.4f pp, worst %.4f pp.\n",
                100.*coarseError/30.,100.*areaError/30.,100.*worst);
    assert(seen>20 && areaError<.25*coarseError && worst<.015);
}

static void crowded()
{
    Field f;
    for(int i=0;i<maxPanels;++i)
        f.panels.push_back({(i%8)*200.,(i/8)*250.,165.,20.,0.,12.,0.,36.});
    for(int i=0;i<maxScenery;++i)
        f.objects.push_back({i%3,(i%8)*360.-540.,(i<16?-1.:1.)*(800.+(i%16)/8*500.)+500.,
                             0.,157.,186.,600.,450.,0.});
    f.items=maxScenery;
    double sum=0.;
    const auto start=std::chrono::steady_clock::now();
    for(int j=0;j<365;++j)
    {
        const double a=(j-182)*.009;
        const Sun sun{.6,.8*std::cos(a),.8*std::sin(a)};
        for(int i=0;i<maxPanels;++i)
        {
            unsigned char cells[25]{};
            sum+=f.cover(i,sun,cells);
        }
    }
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    assert(sum>0. && sum<365.*maxPanels);
    std::printf("365 solar directions, 40 panels, 32 obstacles, 25 cell masks: %.2f ms (sum %.3f).\n",elapsed,sum);
}

int main()
{
    exactEdges();
    canopy();
    sweep();
    crowded();
}
