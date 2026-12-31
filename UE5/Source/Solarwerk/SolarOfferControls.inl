#pragma once
#include "SolarUpgradePreference.h"

// Keep product IDs and the old keyboard order stable. These shortcuts jump
// to an actual compatible offer, not an independent copy of the cart.
namespace solarupgrade::catalog
{
constexpr int tigo=4;
constexpr solarfront::Rect compareLive{1098,30,296,51};
constexpr solarfront::Rect tab(int I){return {30.f+347.f*I,129,339,39};}
constexpr solarfront::Rect compare{790,645,204,43},optimizer{1192,565,189,42},back{44,35,206,49};
constexpr solarfront::Rect model(int Id){return {720.f+140*(Id-1),188,132,42};}
constexpr solarfront::Rect amount(int N,int Limit=5)
{
    return Limit>5?solarfront::Rect{604.f+57*N,238,51,43}:solarfront::Rect{604.f+66*N,238,60,43};
}
constexpr solarfront::Rect kitLink{68,628,542,36};
static_assert(amount(6,6).x+amount(6,6).w<=1007);
// Microinverters use the battery tab for AC storage. Their offer indices
// remain stable for the cart, the live comparison and saved projects.
inline int group(const solar::UpgradeOffer& Q)
{
    if(Q.addPanel()) return 2;
    if(Q.streamACUpgrade()) return 0; // a second/third head, not a storage swap
    return Q.expansion() || Q.addAC()?1:0;
}
inline int first(const solar::Game& G,int Category)
{
    for(int I=0,N=G.upgradeCount();I<N;++I)
        if(group(G.upgradeOffer(I))==Category) return I;
    return -1;
}
inline void select(ASolarPawn& P,int Index)
{
    if(Index!=P.UpgradeChoice)
    {
        P.Session.clearUpgradePacks();
        P.Session.cancelReplacement();
        P.UpgradeChoice=Index;
    }
    P.UpgradeError=false;
}
inline void openGroup(ASolarPawn& P,int First)
{
    auto& G=P.Session;
    const auto Pick=solar::addon::preferred(G,P.Library,First);
    if(Pick.offer<0) return;
    select(P,Pick.offer);
    // Keep a quantity the player has already changed on this quote.
    if(Pick.extra && G.upgrade.packOffer!=Pick.offer)
        P.UpgradeError=!G.setUpgradePacks(Pick.offer,solar::addon::ab3000x,Pick.extra);
}
struct Packs
{
    int id=-1,count=0,least=0,limit=0;
    bool choice=false;
    Packs(const solar::Game& G,const solar::UpgradeOffer& Q)
    {
        if(!Q.valid() || Q.addPanel()) return;
        id=Q.expansion()?Q.pack:Q.extraPack;
        least=int(Q.expansion());
        count=Q.newPacks();
        if(id<0)
            for(int K=0;K<solar::storagePackCount;++K)
                if(solar::retrofit::packLimit(G.cfg,Q,K)>0){id=K;break;}
        if(id<0) return;
        limit=solar::retrofit::packLimit(G.cfg,Q,id);
        choice=!Q.expansion() && solar::retrofit::packLimit(G.cfg,Q,1)>0 && solar::retrofit::packLimit(G.cfg,Q,2)>0;
    }
};
inline bool configure(ASolarPawn& P,const solar::UpgradeOffer& Q,bool Click,float X,float Y,int Adjust,bool Family)
{
    if(Q.addPanel() || (P.UpgradeSpot>=0 && (!Q.expansion() || Q.station!=P.UpgradeSpot))) return false;
    if(!Click && !Adjust && !Family) return false;
    if(P.UpgradeSpot>=0) Adjust=0; // the arrow keys rotate a focused tower
    auto& G=P.Session;
    const int I=P.UpgradeChoice;
    const Packs Options(G,Q);
    if(!Options.limit) return false;
    int Pack=Options.id,Quantity=Options.count;
    if(Family && Options.choice) Pack=3-Pack;
    if(Click && Options.choice)
        for(int Id:{1,2}) if(model(Id).hit(X,Y)) Pack=Id;
    if(Click)
        for(int N=Options.least;N<=Options.limit;++N) if(amount(N,Options.limit).hit(X,Y)) Quantity=N;
    Quantity=std::clamp(Quantity+Adjust,Options.least,Options.limit);
    if(Pack==Options.id && Quantity==Options.count) return Click && (amount(Quantity,Options.limit).hit(X,Y) ||
        (Options.choice && model(Pack).hit(X,Y)));
    P.UpgradeError=!G.setUpgradePacks(I,Pack,Quantity);
    return true;
}
inline FString acTitle(const solar::UpgradeOffer& Q)
{
    if(Q.streamACUpgrade()) return FString::Printf(TEXT("+ %d × STREAM AC 5000"),Q.quantity)+
        (Q.streamACGateway()?TEXT(" + Gateway"):TEXT(""));
    if(Q.legacyACSet()) return FString::Printf(TEXT("Zendure 2400 AC + %d × AB3000X"),Q.extraPacks+1);
    return FString(UTF8_TO_TCHAR(solar::acStores[Q.acStore].name));
}
inline const TCHAR* rackTitle(int Id)
{
    switch(Id)
    {
    case 0:return TEXT("STREAM AC 5000");
    case 1:return TEXT("2400 AC");
    case 2:return TEXT("2400 AC+");
    case 6:return TEXT("2 × STREAM AC 5000");
    case 7:return TEXT("3 × STREAM AC 5000");
    default:return TEXT("Max AC");
    }
}
inline const TCHAR* packTitle(int Id)
{
    switch(Id)
    {
    case 1:return TEXT("BP2700");
    case 2:return TEXT("BP5000");
    case 3:return TEXT("AB2000L");
    case 4:return TEXT("HB-4020-S");
    case 5:return TEXT("STREAM Akku 5000");
    case 6:return TEXT("B500");
    case 7:return TEXT("AB3000L");
    case solar::bp7000Pack:return TEXT("BP7000");
    case solar::addon::ab3000x:return TEXT("AB3000X");
    default:return TEXT("Zusatzakku");
    }
}
}
