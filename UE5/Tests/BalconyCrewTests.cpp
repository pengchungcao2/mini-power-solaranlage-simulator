#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarBalconyCrew.h"
#include <cassert>
#include <cstdio>

// The two installers who hang a balcony module, from the stand on the deck,
// over the rail and through the alignment. Their carry handles, gloves and
// forearms stay above the handrail, their boots and chests stay inside the
// front railing, both stand inside the side railings and apart from each
// other, the grips stay within reach and their bodies stay behind the module.
// Limb sizes follow UpgradeWorker in SolarUpgradeScene.inl.
using namespace solar;
namespace crew=solar::balconycrew;
namespace {
V unit(V a){ return a*(1./a.size()); }
// Elbow as drawn: upper arm 31.8 cm, forearm 27.7 cm, bent towards the pole.
V bend(V a,V b,V pole,double top,double fore){
    const V axis=unit(b-a);
    const double span=std::max(1.,(b-a).size());
    const double along=(span*span+top*top-fore*fore)/(2.*span);
    const V n=unit(pole-axis*axis.dot(pole));
    return a+axis*along+n*std::sqrt(std::max(0.,top*top-along*along));
}
// Gap between a round limb and the handrail, a 5 cm square bar along y.
double overRail(V a,V b,double radius,double deck){
    double best=1.e9;
    for(int k=0;k<=40;++k){
        const V p=a+(b-a)*(k/40.);
        const double dx=std::max(0.,std::abs(p.x)-crew::railHalf);
        const double dz=std::max(0.,std::abs(p.z-deck-126.1)-2.5);
        best=std::min(best,std::sqrt(dx*dx+dz*dz)-radius);
    }
    return best;
}
struct Least { double glove=1.e9,stem=1.e9,arm=1.e9,boot=1.e9,chest=1.e9,side=1.e9,pair=1.e9,module=1.e9,reach=0.; };
}
int main(){
    Least least;
    int layouts=0,frames=0;
    const double shifts[][3]={{0.,0.,0.},{10.,-3.8,.2},{-6.,5.,0.},{2.,0.,0.}};
    for(int panel=0;panel<4;++panel)for(int angle:{60,65,70,75,90})for(int count=1;count<=4;++count)for(int turn=0;turn<2;++turn){
        Build b{Site::Balcony,panel,0,count};
        b.wallAngle=angle;
        b.resetPose();
        if(b.count!=count || !b.layoutOK() || (turn && !b.rotatePanel(0)))continue;
        ++layouts;
        const double deck=b.platform(),side=b.limits(Face::Terrace).side;
        for(int i=0;i<b.count;++i)for(const auto& shift:shifts)for(int frame=0;frame<=150;++frame){
            // 0: on the stand. 1 to 100: carried over the rail. 101 to 150: lowered and aligned.
            V centre=crew::pass(b,i,std::min(frame,100)/100.);
            double stride=0.;
            if(frame>0 && frame<=100)stride=crew::stride*crew::walk*std::sin(3.14159265358979*frame/100.);
            if(frame>100){
                const double clearance=std::min(11.,std::abs(shift[0])+std::abs(shift[1])+std::abs(shift[2]));
                const V target=b.local(i,shift[0],shift[1],0.)+V{0.,0.,clearance};
                centre=centre+(target-centre)*crew::ease(0.,1.,(frame-100)/50.);
            }
            ++frames;
            const V rear=b.normal(i)*(-1.),along=b.upAxis(i),wide=b.sideAxis(i);
            double feetY[2]{};
            for(int s:{-1,1}){
                const V crown=centre+(b.handrailHook(i,s)-b.center(i));
                const double high=deck+crew::handle(crown.z-deck);
                assert(high>=crown.z-crew::belowHook-1.e-9 && high<=crown.z+crew::aboveHook+1.e-9);
                const V grip{crown.x+3.1,crown.y,high};
                // Gloves: 14 cm along the bar, 10 cm deep and tall, either side of the stem.
                least.glove=std::min(least.glove,overRail(grip+V{-5.,0.,0.},grip+V{5.,0.,0.},5.,deck));
                // Stem: from the rear channel where level with it, else on the hook.
                const V channel=centre+wide*(s*b.hookV(i))+rear*((b.flex()?.46:1.75)+.9);
                const double level=(high-channel.z)/along.z;
                const V root=std::abs(level)<=b.holeU()+1.5?channel+along*level:V{crown.x-1.2,crown.y,high};
                least.stem=std::min(least.stem,overRail(root,grip,1.33,deck));
                const V feet=crew::feet(b,i,s,grip);
                feetY[s>0]=feet.y;
                least.side=std::min(least.side,side-std::abs(feet.y)-26.);
                // The swinging boot reaches a stride and a toe ahead of the stance.
                least.boot=std::min(least.boot,feet.x-stride-crew::toe-3.5);
                const V hip=feet+V{0.,0.,crew::hips};
                const double forward=crew::shoulderUp*std::sin(crew::lean),up=crew::shoulderUp*std::cos(crew::lean);
                // Chest, 13 cm ahead of the shoulder line, against the handrail.
                const V chest=hip+V{-.74-forward-13.,0.,up-8.};
                if(chest.z<deck+crew::railTop+6.)least.chest=std::min(least.chest,chest.x-crew::railHalf);
                for(int hand:{-1,1}){
                    const V socket=hip+V{-.74-forward,hand*crew::shoulderOut,up};
                    const V wrist=grip+wide*(hand*14.)+V{9.97,-hand*.69,2.38};
                    least.reach=std::max(least.reach,(wrist-socket).size());
                    const V elbow=bend(socket,wrist,V{.42,hand*.77,-.68},31.8,27.7);
                    const double room=std::min(overRail(elbow,wrist,4.5,deck),overRail(socket,elbow,5.5,deck));
                    least.arm=std::min(least.arm,room);
                }
                // Chest, belt and knee stay behind the rear face of the module.
                const double thick=b.flex()?.125:.75;
                for(V body:{chest,hip+V{-12.,0.,6.},feet+V{-14.,0.,50.}}){
                    const V d=body-centre;
                    if(std::abs(d.dot(along))>.5*b.panelHeight(i)+3. || std::abs(d.dot(wide))>.5*b.panelWidth(i)+26.)continue;
                    least.module=std::min(least.module,d.dot(rear)-thick);
                }
            }
            least.pair=std::min(least.pair,feetY[1]-feetY[0]-52.);
        }
    }
    std::printf("%d layouts, %d frames: gloves %.1f cm, stems %.1f cm and arms %.1f cm above the handrail, boots %.1f cm and chests %.1f cm "
                "inside the front railing, %.1f cm to the side railings, %.1f cm between the installers, %.1f cm behind the module, reach %.1f cm\n",
                layouts,frames,least.glove,least.stem,least.arm,least.boot,least.chest,least.side,least.pair,least.module,least.reach);
    std::fflush(stdout);
    assert(layouts>=60);
    assert(least.glove>=4. && least.stem>=8. && least.arm>=3.);
    assert(least.boot>=3. && least.chest>=8. && least.side>=6. && least.pair>=12. && least.module>=3.);
    assert(least.reach<=31.8+27.7+3.2);
    std::puts("PASS: balcony installers clear of handrail, railings, module and each other");
}
