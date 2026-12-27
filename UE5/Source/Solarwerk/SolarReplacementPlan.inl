#pragma once

// Use the very same surface bounds and centimetre coordinates for the plan,
// drag input and the model. The actual installation stays live until checkout.
namespace solarupgrade::placement
{
using Face=solar::Face;
constexpr int screen=3;
constexpr solarfront::Rect open{1040,558,352,50},reset{46,582,292,46};
constexpr solarfront::Rect surface(Face F) {return {46,250.f+46*int(F),292,40};}
constexpr solarfront::Rect area{384,226,608,403};
constexpr solarfront::Rect up{1163,484,106,42},down{1163,532,106,42},
                           left{1040,532,106,42},right{1286,532,106,42};
inline const TCHAR* title(Face F)
{
    switch(F)
    {
    case Face::Ground: return TEXT("Garten");
    case Face::Terrace: return TEXT("Balkon");
    case Face::Facade: return TEXT("Fassade");
    case Face::Roof: return TEXT("Dach");
    case Face::Rear: return TEXT("Dachrückseite");
    case Face::EG: return TEXT("Erdgeschoss");
    case Face::OG: return TEXT("Obergeschoss");
    default: return TEXT("Standort");
    }
}
struct Map
{
    Face face;
    solar::Bounds bounds;
    double scale,vertical;
    explicit Map(const solar::Build& B):
        face(B.unitAnchor().face),bounds(solar::retrofit::replacementBounds(B,face))
    {
        const double slope=std::cos(B.inclination(face)*solar::rad);
        scale=std::min(area.w/(2.*bounds.side),area.h*slope/(bounds.hi-bounds.lo));
        vertical=scale/slope;
    }
    float x(double V) const {return area.center()+float(V*scale);}
    float y(double U) const {return area.mid()-float((U-(bounds.lo+bounds.hi)*.5)*vertical);}
    bool point(float X,float Y,solar::Anchor& At) const
    {
        At={face,(bounds.lo+bounds.hi)*.5+(area.mid()-Y)/vertical,(X-area.center())/scale};
        return bounds.inside(At);
    }
};

inline void input(ASolarPawn& P,bool Click,float X,float Y,bool Hold,bool Enter,bool Back,
                  int Move,int Adjust,bool Cycle,bool Reset)
{
    auto& G=P.Session;
    const auto& R=G.replacement;
    auto on=[&](solarfront::Rect Rect){return Click && Rect.hit(X,Y);};
    if(!R.active || Back)
    {
        G.cancelReplacement();
        P.UpgradePlan=0;
        P.UpgradeError=P.UpgradeDragging=false;
        return;
    }
    if(!Hold || Click) P.UpgradeDragging=false;
    if(Enter)
    {
        P.UpgradeError=!G.confirmReplacement(&P.Life);
        if(!P.UpgradeError) {P.UpgradePlan=0; P.UpgradeDragging=false;}
        return;
    }
    if(Reset || on(reset))
    {
        P.UpgradeError=!G.resetReplacement(&P.Life);
        return;
    }
    const auto& B=R.draft;
    const auto Current=B.unitAnchor();
    for(int K=0;K<int(Face::Auto);++K)
    {
        const auto F=Face(Cycle?(int(Current.face)+1+K)%int(Face::Auto):K);
        if((Cycle || on(surface(F))) && solar::retrofit::replacementSurface(B,F))
        {
            P.UpgradeError=!G.replacementFloor(F,&P.Life);
            if(!Cycle || !P.UpgradeError) return;
        }
    }
    const Map Plan(B);
    Move+=int(on(down))-int(on(up));
    Adjust+=int(on(right))-int(on(left));
    if(Move || Adjust)
    {
        auto Next=Current;
        Next.u-=Move*5.*Plan.scale/Plan.vertical;
        Next.v+=Adjust*5.;
        P.UpgradeError=!G.moveReplacement(Next,&P.Life);
    }
    else if(Click || P.UpgradeDragging)
    {
        solar::Anchor At;
        if(!Plan.point(X,Y,At)) return;
        P.UpgradeDragging=true;
        if(Click || std::abs(At.u-Current.u)>.1 || std::abs(At.v-Current.v)>.1)
            P.UpgradeError=!G.moveReplacement(At,&P.Life);
    }
}
}
