#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <vector>

// Balcony modules against the building: deck boards, slab, fascia and the
// four members of the front railing as drawn by ApartmentBalcony and Rail
// in SolarArt.cpp. Every accepted layout keeps the module clear of all of
// them, its lower edge at least 12 cm above the boards and its upper edge
// no more than 2 cm above the handrail. A module that is too tall for the
// railing cannot be turned upright.
using namespace solar;
namespace {
struct Solid { V c,u,v,n; double hu,hv,hn; const char* name; };
V cross(V a,V b){ return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double reach(const Solid& s,V axis){
    return std::abs(axis.dot(s.u))*s.hu+std::abs(axis.dot(s.v))*s.hv+std::abs(axis.dot(s.n))*s.hn;
}
// Signed gap between two boxes: the largest separation over the 15 axes.
// Negative when they intersect.
double gap(const Solid& a,const Solid& b){
    const V d=b.c-a.c;
    double best=-1.e9;
    auto test=[&](V axis){
        const double size=axis.size();
        if(size<1.e-9)return;
        axis=axis*(1./size);
        best=std::max(best,std::abs(d.dot(axis))-reach(a,axis)-reach(b,axis));
    };
    const V ea[]={a.u,a.v,a.n},eb[]={b.u,b.v,b.n};
    for(V e:ea)test(e);
    for(V e:eb)test(e);
    for(V p:ea)for(V q:eb)test(cross(p,q));
    return best;
}
Solid block(double x0,double x1,double y,double z0,double z1,const char* name){
    return {{(x0+x1)*.5,0.,(z0+z1)*.5},{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},(x1-x0)*.5,y,(z1-z0)*.5,name};
}
std::vector<Solid> building(const Build& b){
    const double depth=b.house().front,side=b.limits(Face::Terrace).side,deck=b.platform();
    return {
        block(0.,depth,side,deck-30.,deck-2.,"slab"),
        block(-1.,2.,side+1.,deck-25.5,deck-4.5,"fascia"),
        block(0.,depth,side-1.,deck-2.,deck,"deck boards"),
        // Front railing: 4.4 cm posts, 7 cm bottom rail, 3.8 cm mid rail, 5 cm handrail.
        block(-2.2,2.2,side,deck,deck+126.1,"railing posts"),
        block(-3.5,3.5,side,deck+.06*126.1-3.5,deck+.06*126.1+3.5,"bottom rail"),
        block(-1.9,1.9,side,deck+.52*126.1-1.9,deck+.52*126.1+1.9,"mid rail"),
        block(-2.5,2.5,side,deck+126.1-2.5,deck+126.1+2.5,"handrail")};
}
Solid module(const Build& b,int i){
    return {b.center(i),b.upAxis(i),b.sideAxis(i),b.normal(i),
            .5*b.panelHeight(i),.5*b.panelWidth(i),b.flex()?.125:1.5,"module"};
}
}
int main(){
    int layouts=0,upright=0,refused=0;
    double least=1.e9,lowest=1.e9,highest=-1.e9;
    for(int panel=0;panel<4;++panel)for(int angle:{60,65,70,75,90})for(int count=1;count<=4;++count)
        for(int step:{0,1,2})for(int turn=0;turn<2;++turn){
            Build b{Site::Balcony,panel,0,count};
            b.wallAngle=angle;
            b.heightStep=step;
            b.resetPose();
            if(b.count!=count || !b.layoutOK())continue;
            if(turn){
                // Framed modules are 176 or 196 cm long. Upright they would
                // hang 30 to 77 cm below the boards.
                const bool turned=b.rotatePanel(0);
                assert(turned==b.balconyFits(b.length()));
                assert(turned==b.flex());
                if(!turned){
                    ++refused;
                    assert(!b.transposed(0) && b.layoutOK());
                    continue;
                }
                ++upright;
            }
            const auto parts=building(b);
            const double deck=b.platform();
            for(int i=0;i<b.count;++i){
                const auto m=module(b,i);
                const double s=std::sin(angle*rad),c=std::cos(angle*rad);
                const double low=m.c.z-m.hu*s-m.hn*c-deck,high=m.c.z+m.hu*s+m.hn*c-deck;
                assert(std::abs(low-b.balconyLowEdge(b.panelHeight(i),1.e9))<30.);
                if(low<Build::balconyClear-.011 || high>128.2){
                    std::printf("FAIL panel %d angle %d count %d turn %d: lower edge %.2f cm, upper edge %.2f cm above the boards\n",
                        panel,angle,count,turn,low,high);
                    return 1;
                }
                lowest=std::min(lowest,low);
                highest=std::max(highest,high);
                for(const auto& part:parts){
                    const double room=gap(m,part);
                    if(room<.15){
                        std::printf("FAIL panel %d angle %d count %d turn %d: module %d and %s, gap %.2f cm\n",
                            panel,angle,count,turn,i,part.name,room);
                        return 1;
                    }
                    least=std::min(least,room);
                }
            }
            ++layouts;
        }
    assert(layouts>=100 && upright>0 && refused>0);
    std::printf("PASS: %d balcony layouts (%d upright flexible, %d upright framed refused), lower edge at least %.1f cm above the boards, "
                "upper edge at most %.1f cm, smallest gap to slab, fascia and railing %.2f cm\n",
                layouts,upright,refused,lowest,highest,least);
}
