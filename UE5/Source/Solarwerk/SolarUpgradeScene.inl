// Storage service scene, included in FSolarPainter. All motions use the
// phase fraction supplied by the game. Rendering never commits a purchase.
static double UpgradeEase(double T,double A=0.,double B=1.)
{
    const double U=std::clamp((T-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}

static double UpgradeHeight(int Unit)
{
    switch(Unit)
    {
        case 0: return 18.;
        case 1: case 17: return 22.;
        case 2: return 26.25;
        case 3: return 26.4;
        case 4: return 33.85;
        case 5: return 36.7;
        case 6: return 53.8;
        case 7: return 44.1;
        case 16: return 48.9;
        case solar::solarbankMaxUnit: return SolarMaxHeight(false);
        case solar::Sun500::id: case solar::Sun500::pro: return solar::Sun500::height;
        case solar::Flow2400::id: return solar::Flow2400::height;
        default: return 36.;
    }
}
static FVector UpgradeGround(const solar::Build& B,const solartruck::Landing& Pad)
{
    const double Z=Pad.offsite?solar::groundLevel(Pad.X,Pad.Y):solartruck::CrossingHeight(B,Pad.X);
    return FVector(Pad.X,Pad.Y,Z);
}
static FVector UpgradeGround(const solar::Build& B,bool Panels=false)
{
    return UpgradeGround(B,solartruck::UpgradeLanding(B,Panels));
}

// Keep the pickup in a marked bay for the entire unpacking operation.
// When a player covers the whole road, use the same inspection set on
// its own ground plane, clear of the landscape and the actual installation.
void PickupBay(const solartruck::Landing& Pad,FVector C)
{
    if(!Pad.pickup) return;
    using namespace solarpaint;
    auto Mark=[&](double X,double Y,double Z,FVector Size,int Tint)
    {
        Part(C+FVector(X,Y,Z),Size,Tint);
    };
    if(Pad.offsite)
    {
        Mark(0.,0.,-7.,{9000.,9000.,14.},0x565960);
        for(int I=-4;I<=4;++I)
            Mark(-325.,I*410.,.14,{11.,205.,.28},White);
        Mark(335.,0.,3.,{24.,9000.,7.},Zinc);
        Mark(825.,0.,2.,{956.,9000.,8.},0x90989d);
    }
    for(double X:{-1.,1.})for(double Y:{-1.,1.})
    {
        const double Edge=Y<0.?-150.:395.;
        Mark(X*228.,Edge-Y*37.,.32,{5.,79.,.4},Gold);
        Mark(X*191.,Edge,.32,{69.,5.,.4},Gold);
        if(X<0. && Y<0.) continue;
        const double U=X*252.,V=Edge+Y*22.;
        Mark(U,V,2.,{29.,29.,4.},Rubber);
        for(int I=0;I<5;++I)
        {
            const double Width=23.-4.*I;
            Part(C+FVector(U,V,8.+8.*I),{Width,Width,8.},I%2?White:0xdf561b,FQuat::Identity,1);
        }
    }
}

void PickupOrder(const solar::Build& B,const solar::UpgradeOffer& Offer,const solartruck::Landing& Pad)
{
    const auto C=UpgradeGround(B,Pad);
    PickupBay(Pad,C);
    const auto Turn=FQuat(FVector::UpVector,.5*UE_PI);
    if(Offer.addPanel()) UpgradePanelSkid(B,Offer,C,Turn,0.);
    else
    {
        if(Offer.pallet()) UpgradeSkid(C,Turn);
        UpgradeCarton(C+FVector(0.,0.,Offer.pallet()?12.:0.),FQuat::Identity,Offer,0.);
    }
}

// Stay within the same surveyed space even if both sides of the street
// are obstructed. Preserve the framing distance by raising the camera.
static void PickupEye(FVector C,FVector Aim,FVector& Eye)
{
    const double Range=(Eye-Aim).Size();
    Eye.X=std::clamp(Eye.X,C.X-283.,C.X+283.);
    Eye.Y=std::clamp(Eye.Y,C.Y-424.,C.Y+524.);
    const double D=(Eye-Aim).Size2D();
    Eye.Z=Aim.Z+std::sqrt(std::max(0.,Range*Range-D*D));
}

static void PickupArrival(FVector C,double T,FVector& Eye,FVector& Aim)
{
    const double Approach=UpgradeEase(T);
    Aim=C+FVector(0.,0.,62.);
    Eye=Aim+FVector(-272.,-370.+152.*Approach,392.-97.*Approach);
}

// The delivery lane uses the lowered pedestrian crossing in Street().
// It is separate from the appliance's anchor, even on a balcony or upstairs.
static double ParcelGrade(const solar::Build& B,double X)
{
    return solartruck::CrossingHeight(B,X);
}

void UpgradeLead(FVector A,FVector U,FVector V,FVector End,double D,int Ink)
{
    auto Prev=A;
    for(int I=1;I<=14;++I)
    {
        const double T=I/14.,S=1.-T;
        const auto Point=A*(S*S*S)+U*(3.*T*S*S)+V*(3.*T*T*S)+End*(T*T*T);
        const auto Extra=(Point-Prev).GetSafeNormal()*(D*.082);
        Beam(Prev-Extra,Point+Extra,D,Ink,true);
        Prev=Point;
    }
}

// The same port geometry drives the tool, the animation and the final
// installation. The Ultra has a two-ended lead instead of a cabinet.
static FVector UpgradePort(int Dock,int Station)
{
    if(Dock==2)return {-3.,Station==0?-4.6:4.6,0.};
    return {-7.7,Station==0?-9.:Station==1?9.:0.,-4.9};
}
static int UpgradeBand(int Station)
{
    return Station==0?0x46c9cc:Station==1?0xe6a13e:0x9aa8ec;
}
void UpgradeDock(FVector C,FQuat Q,int Dock,double Connected,bool On)
{
    using namespace solarpaint;
    auto At=[&](double X,double Y,double Z){return C+Q.RotateVector({X,Y,Z});};
    auto Plate=[&](double X,double Y,double Z,FVector Size,int Ink){Part(At(X,Y,Z),Size,Ink,Q);};
    const auto F=Q.RotateVector(FVector::ForwardVector);
    if(Dock==2)
    {
        // STREAM Ultra parallel cable. Two right-angle couplers and a folded
        // service loop, with both of the original mating points retained.
        for(int I=0;I<2;++I){
            const auto End=C+Q.RotateVector(UpgradePort(Dock,I));
            const double Y=I?4.6:-4.6;
            Beam(End,End+F*3.1,3.8,Graphite,true);
            Beam(End+F*.37,End+F*1.12,4.1,Connected>=I+.99?UpgradeBand(I):Iron,true);
            Beam(End+F*3.1,End+F*5.2,3.54,Dark,true);
            Beam(At(.62,Y,0.),At(.62,Y,4.2),2.88,Graphite,true);
            for(int J=0;J<3;++J)
                Beam(At(.62,Y,3.7+.51*J),At(.62,Y,4.01+.51*J),2.21,Dark,true);
            UpgradeLead(At(.62,Y,4.2),At(.62,Y,8.),At(4.,Y,9.),At(4.,Y,15.96),1.27,Graphite);
        }
        // 55.0 cm along the centreline between the two mating planes.
        UpgradeLead(At(4.,-4.6,15.96),At(4.,-4.6,22.1),At(4.,4.6,22.1),At(4.,4.6,15.96),1.27,Graphite);
        return;
    }
    // AE100 Power Dock and STREAM Gateway. Keep the clickable port faces
    // fixed, growing the deeper casting towards the supporting bracket.
    const bool AE=Dock==0;
    const double W=AE?42.9:41.89,H=AE?34.5:25.37,D=AE?17.45:11.;
    const double X=-6.35+D*.5;
    const int Tone=AE?0x303235:0x505153;
    Plate(X,0.,0.,{D,W-3.6,H},Tone);
    Plate(X,0.,0.,{D-.02,W,H-3.6},Tone);
    for(double S:{-1.,1.}){
        for(double T:{-1.,1.}){
            const double Y=S*(W*.5-1.8),Z=T*(H*.5-1.8);
            Beam(At(-6.33,Y,Z),At(-6.37+D,Y,Z),3.6,Tone,true);
            Beam(At(-6.35,Y,Z),At(-6.49,Y,Z),.79,Iron,true);
        }
        if(AE){
            // AE100 overview. Hinged blue and red covers in a framed
            // recess on opposite sides, behind the interactive strip.
            Plate(X,S*W*.5,5.16,{11.13,.14,13.43},Graphite);
            for(double T:{-1.,1.}){
                Plate(X+T*5.25,S*(W*.5+.14),5.16,{.65,.23,13.43},Iron);
                Plate(X,S*(W*.5+.14),5.16+T*6.37,{10.3,.23,.69},Iron);
            }
            Beam(At(X,S*W*.5,5.16),At(X,S*(W*.5+.67),5.16),8.62,Dark,true);
            const int Cover=S>0.?0x923629:0x264f74;
            Beam(At(X,S*(W*.5+.67),5.16),At(X,S*(W*.5+.99),5.16),7.52,
                 Cover,true);
            Plate(X,S*(W*.5+.61),9.03,{4.38,.8,1.34},Cover);
            Plate(X,S*(W*.5+.65),1.25,{2.22,.7,1.52},Cover);
        }
    }
    if(AE){
        Plate(-6.38,0.,7.53,{.18,W-2.13,18.05},0x9ea0a5);
        DeviceLettering(At,"ANKER",-6.59,0.,9.2,1.83,0.,White);
        DeviceLettering(At,"SOLIX",-6.55,0.,6.38,1.18,0.,White);
        Plate(-6.38,0.,-9.08,{.18,W-2.13,15.1},Rim);
        Beam(At(X,15.9,H*.5-.04),At(X,15.9,H*.5+1.79),6.39,Graphite,true);
        Beam(At(X,15.9,H*.5+1.79),At(X,15.9,H*.5+2.01),5.94,Dark,true);
        Plate(X,15.9,H*.5+2.02,{5.32,.14,.08},Graphite);
        Beam(At(-6.43,0.,-10.67),At(-6.64,0.,-10.67),1.62,Iron,true);
        Beam(At(-6.64,0.,-10.67),At(-6.74,0.,-10.67),1.21,Graphite,true);
        Plate(-6.55,0.,-11.98,{.2,.37,.37},On?0x4ab9fc:Iron);
        // Two separate glands, aligned front-to-back under the antenna.
        for(double T:{-1.,1.}){
            const double GX=X+T*3.48,Dia=T>0.?4.26:3.64;
            Beam(At(GX,13.65,-H*.5+.08),At(GX,13.65,-H*.5-1.42),Dia,Rim,true);
            Beam(At(GX,13.65,-H*.5-1.42),At(GX,13.65,-H*.5-2.85),Dia*.86,Graphite,true);
            Beam(At(GX,13.65,-H*.5-2.85),At(GX,13.65,-H*.5-3.34),Dia*.72,Dark,true);
        }
        for(int K=0;K<6;++K)Plate(-6.54,(K-2.5)*5.82,-13.66,{.2,1.89,.36},On?0x4ab9fc:Iron);
    }else{
        Plate(-6.38,0.,.5,{.18,W-1.42,H-2.13},0xbfc1c3);
        Plate(-6.46,0.,-H*.5+1.04,{.14,W-1.56,1.13},Iron);
        for(double S:{-1.,1.})Plate(-6.33,S*(W*.5-.8),.5,{.39,.24,H-2.19},Graphite);
        DeviceLettering(At,"ECOFLOW",-6.55,-13.33,-9.41,.84,0.,Iron);
        Beam(At(X,W*.5-.09,1.8),At(X,W*.5+1.54,1.8),3.61,Graphite,true);
        Beam(At(X,W*.5+1.54,1.8),At(X,W*.5+1.83,1.8),3.36,Zinc,true);
        for(double Y:{5.16,12.41}){
            Beam(At(X,Y,-H*.5+.09),At(X,Y,-H*.5-.53),4.99,Rim,true);
            Beam(At(X,Y,-H*.5-.53),At(X,Y,-H*.5-1.31),3.7,Graphite,true);
            Beam(At(X,Y,-H*.5-1.31),At(X,Y,-H*.5-2.91),4.13,Rim,true);
            Beam(At(X,Y,-H*.5-2.91),At(X,Y,-H*.5-3.31),3.31,Graphite,true);
        }
    }
    Plate(-6.51,0.,-4.9,{.24,W-3.2,6.17},Graphite);
    // A separate grid socket, plus the capped fourth station on the AE100.
    for(int I=0;I<(AE?2:1);++I){
        const double Y=I?-16.4:16.4;
        Beam(At(-6.61,Y,-4.9),At(-7.23,Y,-4.9),4.6,Rim,true);
        Beam(At(-7.23,Y,-4.9),At(-7.7,Y,-4.9),3.89,I?Dark:0x297970,true);
        DeviceLettering(At,I?"AC 4":"GRID",-6.54,Y,-.64,.73,0.,Dark);
    }
    for(int I=0;I<solar::stationLimit(Dock);++I){
        const auto Port=UpgradePort(Dock,I);
        const auto End=C+Q.RotateVector(Port);
        Beam(End+F*1.35,End+F*.37,4.6,Rim,true);
        Beam(End+F*.37,End,3.8,Connected>=I+.99?UpgradeBand(I):0x10181e,true);
        Plate(-6.52,Port.Y,1.3,{.7,4.3,.51},UpgradeBand(I));
    }
}

// One independently routed, strain-relieved lead per controller. The
// lateral run is enclosed in the tray. After a sweep out of the side gland
// each cable hangs in a short service loop below its own interconnect.
static FVector LoosePlug() {return {-23.,0.,-12.};}
void UpgradeCable(FVector Head,FQuat Q,int Unit,FVector Hub,int Dock,int Station,double Plug,bool Service=false,bool Selected=true)
{
    using namespace solarpaint;
    const auto X=Q.RotateVector(FVector::ForwardVector),Y=Q.RotateVector(FVector::RightVector);
    const auto Z=Q.RotateVector(FVector::UpVector);
    const auto Port=UpgradePort(Dock,Station);
    const auto Tip=Hub+Q.RotateVector(Port+LoosePlug()*(1.-Plug))+Z*(5.*std::sin(UE_PI*Plug));
    const auto Back=Tip-X*5.;
    if(Unit==solar::solarbankMaxUnit)
    {
        // The AE111 stays upright on its own tray. Only the plug on the
        // Power Dock follows the primary rack's pitch.
        const auto Start=Head+SolarMaxACPort(false);
        const auto Exit=Start+Y*4.2;
        const auto Front=Head+FVector(-24.,40.,26.);
        const auto Near=Head+FVector(-26.,Hub.Y<Head.Y?-35.:40.,22.);
        Beam(Start,Exit,3.14,Graphite,true);
        Beam(Exit-Y*.68,Exit,3.26,UpgradeBand(Station),true);
        UpgradeLead(Exit,Exit+Y*2.2,Front+FVector(8.,0.,1.),Front,1.38,Graphite);
        UpgradeLead(Front,Front+FVector(-4.,0.,-2.),Near+FVector(-3.,0.,-2.),Near,1.38,Graphite);
        UpgradeLead(Near,Near+FVector(-3.,0.,-4.),Back-X*12.-Z*5.,Back,1.38,Graphite);
        Beam(Back,Tip,3.8,Dark,true);
        Beam(Back+X*2.7,Back+X*3.6,4.1,Plug>.99?UpgradeBand(Station):Selected?Gold:Graphite,true);
        Beam(Tip,Tip+X*2.8,1.95,Alloy,true);
        return;
    }
    const bool Eco=Unit==16 || Unit==7;
    const auto Start=Head+Q.RotateVector(Eco?StreamSocket(Unit,true):
        Unit==4?FVector(9.55,23.9,33.85*.847):FVector(6.75,23.9,26.25*.692));
    const auto Axis=Eco?X:Y;
    const auto Exit=Start+Axis*(Eco?1.54:4.2);
    Beam(Start,Exit,2.85,Graphite,true);
    Beam(Exit-Axis*.66,Exit,2.96,UpgradeBand(Station),true);
    const double Run=Service?25.:18.94;
    const auto Turn=Head+X*Run+Y*11.+Z*(FVector::DotProduct(Start-Head,Z)-8.);
    const double BaseZ=Dock==2?(Service?36.:32.):(Service?55.:49.);
    const auto Floor=Hub-Z*BaseZ;
    const auto Seat=Turn-Z*(FVector::DotProduct(Turn-Floor,Z)-6.05);
    if(Service){
        const double Rise=(Turn-Seat).Size();
        Part((Turn+Seat)*.5+X*2.15,{1.9,3.2,Rise+1.6},Iron,Q);
        Part(Seat+X*1.41,{4.5,4.1,1.83},Zinc,Q);
    }
    if(Eco)UpgradeLead(Exit,Exit+X*(Service?10.:3.),Turn+Z*4.,Turn,1.38,Graphite);
    else{
        const auto Corner=Head+X*Run+Y*28.7+Z*(FVector::DotProduct(Start-Head,Z)-2.);
        UpgradeLead(Exit,Exit+X*4.,Corner-X*4.,Corner,1.38,Graphite);
        UpgradeLead(Corner,Corner-Y*9.,Turn+Z*5.,Turn,1.38,Graphite);
    }
    UpgradeDrop(Turn,Seat,Q,1.38,Graphite);
    const double Side=Station==0?-1.:1.;
    const auto Gland=Floor+X*(Run-FVector::DotProduct(Hub-Head,X))+Y*(Port.Y+Side*5.)+Z*6.05;
    const auto Bend=Hub-X*3.+Y*(Port.Y+Side*3.)-Z*(Dock==2?15.:26.);
    Beam(Gland,Gland+Z*1.3,2.4,Iron,true);
    UpgradeLead(Gland,Gland+Z*12.,Bend+X*8.-Z*4.,Bend,1.38,Graphite);
    UpgradeLead(Bend,Bend-X*9.+Z*4.,Back-X*11.-Z*8.,Back,1.38,Graphite);
    Beam(Back,Tip,3.8,Dark,true);
    Beam(Back+X*2.7,Back+X*3.6,4.1,Plug>.99?UpgradeBand(Station):Selected?Gold:Graphite,true);
    Beam(Tip,Tip+X*2.8,1.95,Alloy,true);
}

void UpgradeStackPieces(const solar::Build& B,int Station,FVector Base,FQuat Q,bool On)
{
    const int Pack=B.stationPack(Station);
    const double X=UpgradePackX(B.stationUnit(Station),Pack);
    for(int I=0;I<B.stationPacks(Station);++I)
        UpgradeModule(Base+Q.RotateVector({X,0.,I*UpgradePitch(Pack)}),Q,Pack,On);
}

void UpgradePeer(const solar::Game& G,FQuat Q,double FirstBase,bool Ready)
{
    using namespace solarpaint;
    const auto& B=G.cfg;
    auto At=[&](double X,double Y,double Z){return P(B.unitAt(X,Y,Z));};
    const int Dock=B.dock;
    const bool Wall=B.unitAnchor().face==solar::Face::Facade;
    const double Rear=22.5;
    const double Bridge=B.stationOffset(1)*.5;
    const double Z=Dock==2?32.:49.;
    const auto Hub=At(0.,Bridge,Z);
    const double Third=B.stationCount()>2?B.stationOffset(2):0.;
    const double End=B.maxDocked()?Bridge:Bridge*2.;
    const double Low=std::min({0.,End,Third}),High=std::max({0.,End,Third});
    UpgradeTrunk(At(0.,0.,0.),Q,Low-19.,High+19.,Wall,false);
    if(Dock!=2)
    {
        Part(At(Rear,Bridge,(Z+1.42)*.5),{4.,6.,Z-1.42},Iron,Q);
        const double Back=Dock==0?11.1:4.65;
        Part(At((Rear+Back)*.5,Bridge,Z),{Rear-Back,7.,6.},Zinc,Q);
        Part(At(Rear,Bridge,1.42),{7.,22.,2.84},Dark,Q);
    }
    UpgradeDock(Hub,Q,Dock,B.stationCount(),Ready);
    UpgradeCable(At(0.,0.,FirstBase),Q,B.unit,Hub,Dock,0,1.);
    if(B.maxDocked())
    {
        // Reuse the AE111 wall brackets / self-levelling feet and leave
        // every DC inlet capped. Only the AC lead reaches the dock.
        DeviceBody(B,&G,true,nullptr,1);
        UpgradeCable(P(B.maxDockAt(0.,0.,solar::maxbank::base)),Q,B.peer,Hub,Dock,1,1.);
        return;
    }
    for(int S=1;S<B.stationCount();++S){
        const double Span=S==1?Bridge*2.:Third;
        const double Lift=UpgradeStack(B,S);
        // Stop the support below the cabinet shoulder even on the short
        // E2700. The crossmember retains the vertical cable clips.
        const double HighPoint=13.+Lift+UpgradeHeight(B.stationUnit(S))-8.;
        for(double J:{-16.,16.})
        {
            if(!Wall){
                Part(At(1.,Span+J,.72),{46.,5.6,1.44},Rubber,Q);
                Part(At(1.,Span+J,2.12),{45.7,4.7,1.38},Iron,Q);
            }
            Part(At(Rear,Span+J,(HighPoint+2.)*.5),{3.8,4.,HighPoint-2.},Zinc,Q);
            Beam(At(Rear,Span+J,2.),At(-15.,Span+J,11.3),2.6,Iron);
            Part(At(0.,Span+J,11.4),{42.,3.6,2.},Dark,Q);
        }
        Part(At(20.64,Span,(HighPoint+6.)*.5),{1.4,31.,HighPoint-6.2},Iron,Q);
        UpgradePlinth(At(0.,Span,13.),Q,S);
        UpgradeStackPieces(B,S,At(0.,Span,13.),Q,Ready);
        const auto Head=At(0.,Span,13.+Lift);
        const FUpgradeSample Peer{B.stationUnit(S),Head,Q,Ready,S};
        Equipment(G,true,&Peer);
        UpgradeCable(Head,Q,Peer.Unit,Hub,Dock,S,1.);
    }
}

void UpgradeSkid(FVector Base,FQuat Q)
{
    using namespace solarpaint;
    auto Slat=[&](double X,double Y,double Z,FVector Size,int Ink){
        Part(Base+Q.RotateVector(FVector(X,Y,Z)),Size,Ink,Q);
    };
    for(double X:{-46.,0.,46.})
    {
        Slat(X,0.,1.,{10.,120.,2.},0x9b6946);
        for(double Y:{-52.,0.,52.})Slat(X,Y,5.9,{10.,14.,7.8},Timber);
    }
    for(int I=-4;I<=4;++I)
    {
        Slat(0.,13.5*I,10.9,{104.,12.,2.2},I%2?Timber:0xa5734c);
        for(double X:{-46.,46.})Slat(X,13.5*I,12.03,{.65,.65,.1},Iron);
    }
}

static double UpgradeAddedHeight(const solar::UpgradeOffer& Offer)
{
    return UpgradePitch(Offer.newPack())*Offer.newPacks();
}
// A STREAM order can add a single head to an existing pair. The carton
// contains only the incoming hardware, in columns of at most two packs.
static int ACDeliveryColumns(const solar::UpgradeOffer& Offer)
{
    return std::max(1,std::max(Offer.addAC()?Offer.quantity:0,(Offer.newPacks()+1)/2));
}
static double UpgradeBoxHeight(const solar::UpgradeOffer& Offer,double Open=0.)
{
    const int Heads=solar::streamACHeads(Offer.acStore);
    if(Heads>1){
        const int Columns=ACDeliveryColumns(Offer),Rows=(Offer.newPacks()+Columns-1)/Columns;
        const double Full=7.+Rows*solar::packPitch(5)+(Offer.addAC()?48.9:0.)+(Offer.streamACGateway()?36.685:0.);
        return Rows?FMath::Lerp(Full,7.+solar::packPitch(5),UpgradeEase(Open,.35,.48)):Full;
    }
    const double Stack=UpgradeAddedHeight(Offer);
    // The AE100 top cap and the two glands also need to clear the lid
    // when it is shipped alongside the shorter Solarbank 3.
    const double Full=std::max(Offer.newDock() && Offer.dock==0?45.2:0.,
        7.+Stack+(Offer.addAC()?ACStoreHeight(Offer.acStore):Offer.expansion()?0.:UpgradeHeight(Offer.unit)));
    if(Offer.newPacks()<=int(Offer.expansion())) return Full;
    // Take the upper sleeves off first, leaving only the bottom flaps to
    // unfold. A two-metre carton wall cannot swing through the service bay.
    return FMath::Lerp(Full,7.+UpgradePitch(Offer.newPack()),UpgradeEase(Open,.35,.48));
}

void UpgradeIncoming(const solar::UpgradeOffer& Offer,FVector Bottom,bool On,bool Exposed=true)
{
    const int Pack=Offer.newPack();
    const double Offset=Offer.expansion()?0.:UpgradePackX(Offer.unit,Pack);
    for(int I=0;I<Offer.newPacks();++I)
        UpgradeModule(Bottom+FVector(Offset,0.,I*UpgradePitch(Pack)),FQuat::Identity,Pack,On,
            Exposed && Offer.expansion() && I+1==Offer.newPacks());
}

static bool UpgradeWideCarton(const solar::UpgradeOffer& Offer)
{
    return Offer.unit==solar::solarbankMaxUnit || Offer.acStore==solar::solarbankMaxAC ||
           Offer.newPack()==solar::bp7000Pack;
}
static double UpgradeSpacing(const solar::Build& B,const solar::UpgradeOffer& Offer)
{
    if(B.maxDocked() || (Offer.newDock() && Offer.unit==solar::solarbankMaxUnit))
        return solar::Build::maxDockSpacing;
    return (Offer.pair()?Offer.dock:B.dock)==2?72.:103.;
}
static double UpgradeBoxWidth(const solar::UpgradeOffer& Offer)
{
    if(solar::streamACHeads(Offer.acStore)>1)
        return std::max(Offer.streamACGateway()?52.:40.,33.5*ACDeliveryColumns(Offer)+3.);
    // Allow room on both sides for the grid socket and the PV collars.
    return UpgradeWideCarton(Offer)?76.:65.;
}
static double UpgradeBoxDepth(const solar::UpgradeOffer& Offer)
{
    if(solar::streamACHeads(Offer.acStore)>1)return 44.;
    if(Offer.newDock() && Offer.dock==0)return 65.;
    if(UpgradeWideCarton(Offer))return 42.;
    return Offer.newDock()?55.:solar::Sun500::supports(Offer.unit)?42.:39.;
}
static double UpgradeLoadX(const solar::UpgradeOffer& Offer)
{
    return !Offer.newDock()?0.:Offer.dock==0?-11.5:-8.;
}
static FVector UpgradeDockInBox(int Dock)
{
    return Dock==0?FVector(17.,0.,23.5):Dock==1?FVector(18.,0.,18.7):FVector(18.,0.,4.65);
}
// Temporary spreader, like the lifting tackle on the AC storage stand.
// The jaws close on the upper side walls above the connector covers.
void UpgradeDockLift(FVector Center,int Dock,double Place)
{
    using namespace solarpaint;
    if(Dock==2)return; // The parallel lead has no cabinet.
    const double Lower=UpgradeEase(Place,.25,.44);
    const double Open=1.-UpgradeEase(Place,.44,.51)+UpgradeEase(Place,.96,1.);
    const double Shift=22.*(1.-Lower),Half=Dock==0?21.45:20.945;
    const double Grip=(Dock==0?13.7:8.3)+Shift,Bar=(Dock==0?24.:19.)+Shift;
    const double Edge=Half+1.6*Open,Arm=Edge+1.8;
    auto At=[&](double Y,double Z){return Center+FVector(Dock==0?2.375:-.85,Y,Z);};
    constexpr int Paint=0xe6a026;
    for(double S:{-1.,1.}){
        Part(At(S*(Edge+.45),Grip),{6.5,.9,3.2},Rubber);
        Part(At(S*(Edge+1.5),Grip),{5.8,1.2,2.7},Paint);
        Part(At(S*Arm,(Bar+Grip)*.5),{2.8,1.2,Bar-Grip},Iron);
        Beam(At(S*Arm,Bar),At(S*1.2,Bar+10.),.72,Graphite,true);
    }
    Part(At(0.,Bar),{3.,2.*Half+8.5,2.4},Paint);
    Part(At(0.,Bar+10.),{2.8,3.8,3.2},Iron);
    Beam(At(0.,Bar+11.6),At(0.,Bar+260.),.78,Graphite,true);
}
static double StrapHeight(double H) { return std::max(16.5,H*.59); }
static double StrapOffset(double Extended) { return 1.48+5.25*Extended; }

void UpgradeCarton(FVector Base,FQuat Q,const solar::UpgradeOffer& Offer,double Open,double Extended=0.)
{
    using namespace solarpaint;
    const double D=UpgradeBoxDepth(Offer),W=UpgradeBoxWidth(Offer),H=UpgradeBoxHeight(Offer,Open);
    constexpr int Kraft=0xbc8b55, Edge=0x9d6d3e;
    auto At=[&](double X,double Y,double Z){return Base+Q.RotateVector(FVector(X,Y,Z));};
    auto Panel=[&](double X,double Y,double Z,FVector Size,int Ink){Part(At(X,Y,Z),Size,Ink,Q);};
    // Two access channels in the bottom insert let the fork toes slide
    // under the store while the forward and rear pads carry its weight.
    Panel(0.,0.,.575,{D,W,1.15},Edge);
    const double Offset=UpgradeLoadX(Offer),Limit=(D-1.)*.5;
    const double Support=std::max(4.,2.*UpgradeHalfWidth(Offer.unit)-16.);
    auto Pad=[&](double A,double B,double Span){
        Panel((A+B)*.5,0.,1.875,{B-A,Span,1.45},0xe3ddd2);
    };
    Pad(-Limit,Offset-14.3,W-1.);
    Pad(Offset-14.3,Offset+6.3,Support);
    Pad(Offset+6.3,Limit,W-1.);
    if(Offer.newDock() && Offer.dock!=2){
        const auto DockSeat=UpgradeDockInBox(Offer.dock);
        const double Thickness=DockSeat.Z-2.6-(Offer.dock==0?17.25:12.685);
        Panel(DockSeat.X,-8.,2.6+Thickness*.5,{9.,19.,Thickness},0xe3ddd2);
    }
    // Break the corner tape and lay the sleeve out on its four bottom
    // creases. The lift can now slide the load out at pallet height.
    const double EndLimit=solarmotion::CartonFold::endAngle(StrapHeight(H),Offer.pallet());
    const double Sleeve=UpgradeBoxHeight(Offer,1.);
    for(double S:{-1.,1.})
    {
        solarmotion::CartonFold Fold(Open,S);
        if(Offer.newPacks()>int(Offer.expansion())){
            // Fold both lid flaps outside the stack before collapsing
            // the upper sleeves. The four walls still open in sequence.
            const solarmotion::CartonFold Lid(Open*1.6,S);
            Fold.Wing=Lid.Wing;
            Fold.Tab=Lid.Tab;
        }
        const auto FaceQ=Q*FQuat(FVector::RightVector,S*Fold.Face*UE_PI*.5);
        const auto EndQ=Q*FQuat(FVector::ForwardVector,-S*Fold.End*EndLimit);
        const auto Pivot=At(S*(D-.82)*.5,0.,1.45),End=At(0.,S*(W-.82)*.5,1.45);
        auto Face=[&](double X,double Y,double Z,FVector Size,int Ink){
            Part(Pivot+FaceQ.RotateVector({S*X,Y,Z-1.45}),Size,Ink,FaceQ);
        };
        Part(End+EndQ.RotateVector({0.,0.,(H-1.45)*.5}),{D,.82,H-1.45},Edge,EndQ);
        // A 28 mm grip folds against the short side. All five parts follow
        // the flap when the sleeve opens, and never float above the carton.
        if(!Offer.pallet())
        {
            auto Side=[&](double X,double Y) {
                return End+EndQ.RotateVector({12.-D*.5+X,S*(.41+Y),StrapHeight(H)-1.45});
            };
            const double Gap=StrapOffset(Extended);
            Beam(Side(-7.,Gap),Side(7.,Gap),2.8,Rubber,true);
            for(double EdgeSign:{-1.,1.})
            {
                const auto Rivet=Side(EdgeSign*9.4,.15);
                Part(Rivet,{3.7,.5,4.35},0x735138,EndQ);
                Beam(Rivet,Side(EdgeSign*7.,Gap),1.85,Rubber,true);
            }
        }
        Face(0.,0.,(H+1.45)*.5,{.82,W-1.,H-1.45},Kraft);
        // Allow one cardboard thickness at the crease so the back of the
        // lid rests against the wall instead of occupying the same plane.
        const auto Wing=FaceQ*FQuat(FVector::RightVector,S*Fold.wingTurns(Sleeve,D)*UE_PI*.5);
        const auto Root=Pivot+FaceQ.RotateVector({S*.84*Fold.Wing,0.,H-1.15});
        Part(Root+Wing.RotateVector({-S*D*.25,0.,0.}),{D*.5,W,.65},Kraft,Wing);
        Part(Root+Wing.RotateVector({-S*(D*.5-1.6),0.,.39}),{3.15,W,.22},0xd2ab70,Wing);
        const auto Tab=EndQ*FQuat(FVector::ForwardVector,-S*Fold.Tab*UE_PI*1.5);
        Part(End+EndQ.RotateVector({0.,S*.84*Fold.Tab,H-1.91})+Tab.RotateVector({0.,-S*6.4,0.}),{D-1.,12.8,.65},Edge,Tab);
        Face(.48,S*22.,(H+1.45)*.5,{.22,2.2,H-1.45},0xa97948);
        for(int I=1;I<=Offer.newPacks()-int(Offer.expansion());++I){
            const double Joint=2.6+I*UpgradePitch(Offer.newPack());
            if(Joint>H-6.) break;
            Face(.48,0.,Joint,{.14,W-2.,.84},Edge);
            Part(End+EndQ.RotateVector({0.,S*.49,Joint-1.45}),{D,.17,.84},0x775539,EndQ);
        }
        if(S<0.){
            Face(.60,0.,H*.52,{.36,22.,15.},White);
            for(int J=0;J<3;++J)Face(.81,-1.+J,H*.52+5.-J*1.6,{.12,15.-J*3.,.5},Dark);
            for(int J=0;J<16;++J)Face(.81,-8.+J,H*.52-3.,{.11,J%3?.38:.73,4.7},Graphite);
        }
        if(Offer.pallet() && Open<.09)
        {
            Panel(-D*.5-.21,S*22.,H*.5,{.24,2.2,H},0x245d53);
            Panel(0.,S*22.,H+.96,{D+.54,2.2,.35},0x245d53);
        }
    }
}

// Use the articulated installation glove while taking or releasing a parcel.
// Its palm uses the same wrist datum as the baked 28 mm handle grip.
bool CourierGlove(FVector Grip,FQuat Palm,double S,double Open,double Unhook)
{
    if(Open<=0.) return false;
    const int Hand=S<0.?14:16;
    if(!HasModel(Hand) || !HasModel(Hand+1)) return false;
    for(int I=18;I<=23;++I) if(!HasModel(I)) return false;
    const auto Origin=Grip+Palm.RotateVector({-1.30,0.,3.47});
    Model(Hand,Origin,Palm);
    Model(Hand+1,Origin,Palm);
    constexpr double Length[]={.945,1.,.945,.81};
    constexpr double Width[]={1.06,1.085,1.02,.925};
    for(int I=0;I<4;++I)
    {
        const double K=Length[I],Y=(I-1.5)*2.12;
        const double Ease=solarmotion::ParcelRelease::digit(Open,I);
        const auto Base=Origin+Palm.RotateVector({(1.-K)*3.1,-S*Y,-(1.-K)*1.44});
        const auto Fan=Palm*FQuat(FVector::UpVector,-S*Y*.031*Ease);
        const auto First=Fan*FQuat(FVector::RightVector,solar::rad*(17.-18.*Ease));
        const auto Mid=Base+First.GetAxisX()*(3.68*K);
        const double Wrap=I==3?80.:82.;
        const auto Pad=Fan*FQuat(FVector::RightVector,solar::rad*FMath::Lerp(Wrap,12.+I*2.,Ease));
        const FVector Scale(K,Width[I],Width[I]);
        Model(18,Base,First,Scale);
        Model(19,Base,First,Scale);
        Model(20,Mid,Pad,Scale);
    }
    // Unhook the opposing thumb outside the index finger, using two
    // fixed-length bones about the sewn thumb saddle.
    const auto Root=Origin+Palm.RotateVector({-4.50,S*4.25,-1.47});
    const auto Thumb=FVector(2.26+.73*Unhook,S*(.37+1.6*Unhook),-2.83+1.98*Unhook);
    const auto Tip=FVector(2.13+.71*Unhook,S*(-1.08+1.2*Unhook),-1.48+1.19*Unhook);
    const auto First=Palm*FRotationMatrix::MakeFromXY(Thumb,FVector::RightVector).ToQuat();
    const auto Last=Palm*FRotationMatrix::MakeFromXY(Tip,FVector::RightVector).ToQuat();
    const FVector Scale(3.65/3.54,1.33,1.28);
    Model(21,Root,First,Scale);
    Model(22,Root,First,Scale);
    Model(23,Root+First.GetAxisX()*3.65,Last,{2.85/2.94,1.24,1.21});
    return true;
}

struct FCourierMove
{
    double Hold=0.,Door=0.,Lower=0.,Free=0.,Open=0.,Unhook=0.;
    double Turn=0.,Progress=0.,Pivot=-1.,ReturnAngle=0.,RecoverySquat=-1.;
    FVector Travel=FVector::ZeroVector;
    int Steps=0;
};

// The suit parts, gloves, boots and facial rig are the same assets as the
// existing pallet operator. Targets are world-space grip locations.
void ParcelCourier(FVector Feet,FVector Facing,FVector Left,FVector Right,double Walk,double Stride,double Time,bool Shuttle=false,
                   const solar::Build* Crossing=nullptr,const FCourierMove* Parcel=nullptr)
{
    using namespace solarpaint;
    const auto Up=FVector::UpVector;
    const auto F=Facing.GetSafeNormal(),Across=FVector(F.Y,-F.X,0.);
    const auto Base=FRotationMatrix::MakeFromYZ(F,Up).ToQuat();
    const auto Centre=(Left+Right)*.5;
    const double Reach=Centre.Z-Feet.Z;
    const double Free=Parcel?Parcel->Free:0.;
    const double Low=Parcel && Parcel->RecoverySquat>=0.?Parcel->RecoverySquat:
        (1.-UpgradeEase(Reach,21.,100.))*(1.-Free*Free*Free);
    const double Hold=Parcel?Parcel->Hold:0.;
    const double DoorReach=Parcel?Parcel->Door:0.;
    const double Looking=Parcel?Parcel->Turn:0.;
    const double Support=Parcel?Walk*std::cos(Stride):0.;
    const double Lean=.2-.11*Free*Free+.8*Low+.037*std::sin(Time*5.)+.071*Hold*(1.-Low);
    const auto Turn=Base*FQuat(Up,.032*Support-.104*Looking)*FQuat(FVector::ForwardVector,-Lean)*
        FQuat(FVector::RightVector,.018*Support);
    auto Hips=Feet+Up*(94.-50.*Low+Walk*1.9*std::sin(Stride*2.))-F*(11.*Low)+Across*(1.9*Support);
    struct FStance { FVector Sole,Ankle; FQuat Shoe; };
    FStance Stance[2];
    for(double S:{-1.,1.})
    {
        auto& Leg=Stance[S>0.?1:0];
        auto Foot=Feet+Across*(S*(12.+Low*6.))-F*(10.*Low);
        Leg.Shoe=Base;
        if(Parcel && Parcel->Pivot>=0. && Crossing)
        {
            const bool Back=Parcel->ReturnAngle>0.;
            const auto Pose=solarmotion::pairedStep(Parcel->Pivot,Back?S<0.:S>0.);
            const FQuat Sweep(Up,(Parcel->Pivot-Pose.Position)*(Back?-Parcel->ReturnAngle:UE_PI));
            const double Heel=solarmotion::ParcelPath::heel;
            const auto CentreFoot=Feet-F*(Heel+(Back?10.*(1.-Parcel->Pivot):0.));
            if(Back) Foot=CentreFoot+F*Heel+Across*(S*(18.-6.*Pose.Position));
            Foot=CentreFoot+Sweep.RotateVector(Foot-CentreFoot);
            Foot.Z=ParcelGrade(*Crossing,Foot.X)+.04+Pose.Lift;
            Leg.Shoe=Sweep*Base;
        }
        else if(Parcel && !Parcel->Steps && Crossing)
        {
            const bool Close=Parcel->Travel.Y>0.;
            const auto Pose=solarmotion::pairedStep(Parcel->Progress,Close?S>0.:S<0.,Close);
            Foot+=Parcel->Travel*(Pose.Position-Parcel->Progress);
            Foot.Z=ParcelGrade(*Crossing,Foot.X)+.04+Pose.Lift;
        }
        else if(Parcel && Parcel->Steps && Crossing)
        {
            const auto Pose=solarmotion::parcelStep(Parcel->Progress,std::abs(Parcel->Steps),S<0.,Parcel->Steps<0);
            // The final footsteps land in the wider squat stance. The
            // hips may move back during lowering, but the soles stay put.
            if(Parcel->Steps>0 && Parcel->ReturnAngle==0.)
            {
                const auto Landing=Feet+Across*(18.*S)+F*(6.*Parcel->Lower-16.);
                Foot=FMath::Lerp(Foot,Landing,UpgradeEase(Pose.Position,.78,1.));
            }
            Foot+=Parcel->Travel*(Pose.Position-Parcel->Progress)+Across*Pose.Side;
            Leg.Shoe=Base*FQuat(Up,Pose.Yaw)*FQuat(FVector::ForwardVector,Pose.Pitch);
            // Pitch the boot about the contacting tread, not the ankle.
            double Floor=ParcelGrade(*Crossing,Foot.X)+.04;
            for(double Lateral:{-3.1,3.1}) for(double Along:{-6.07,8.69,15.45,18.405})
            {
                const auto Point=Leg.Shoe.RotateVector({Lateral,Along,Along>18.?.60:Along>15.?.074:-.04});
                Floor=std::max(Floor,ParcelGrade(*Crossing,Foot.X+Point.X)-Point.Z);
            }
            Foot.Z=Floor+Pose.Lift;
        }
        else
        {
            Foot+=(Shuttle?Across*9.:F*21.)*(Walk*S*std::sin(Stride))
                +Up*(Walk*8.*std::max(0.,S*std::cos(Stride)));
            if(Crossing) Foot.Z+=ParcelGrade(*Crossing,Foot.X)-Feet.Z+.04;
        }
        if(Parcel && Crossing)
        {
            // The tread already touches the surveyed grade. A thin contact
            // under each boot keeps the planted sole readable in broad shade.
            // Sink it through the ground as the foot rises, keeping one batch.
            auto Along=Leg.Shoe.RotateVector(FVector::RightVector);
            const auto CentreSole=Foot+Along*5.2;
            const double Grade=ParcelGrade(*Crossing,CentreSole.X);
            const double Air=UpgradeEase(CentreSole.Z-Grade,.08,4.);
            Along.Z=0.;
            // The pale paving in the front court needs a little more
            // occlusion around the planted heel than the darker asphalt.
            const double Press=Crossing->roof()?UpgradeEase(CentreSole.X,-774.,-736.)*(1.-Air):0.;
            // Keep the front at the toe (+20.42 cm). Extend the back
            // edge under the heel without leaving a mark on toe-off.
            const auto Contact=CentreSole-Along*(1.9*Press);
            Part({Contact.X,Contact.Y,Grade-.01-.14*Air},{14.5+3.4*Press,30.+4.8*Press,.24},0x4a4d50,
                FRotationMatrix::MakeFromYZ(Along,Up).ToQuat(),2);
        }
        Leg.Sole=Foot;
        Leg.Ankle=Foot+Leg.Shoe.RotateVector({0.,-.6,10.7});
        if(Parcel)
        {
            const double Offset=(Hips+Across*(S*10.)-Leg.Ankle).Size2D();
            Hips.Z=std::min(Hips.Z,Leg.Ankle.Z+std::sqrt(std::max(0.,89.7*89.7-Offset*Offset)));
        }
    }
    auto Bend=[&](FVector A,FVector B,FVector Pole,double Top,double Fore)
    {
        const auto Axis=(B-A).GetSafeNormal();
        const double Span=FMath::Max(1.,(B-A).Size());
        const double Along=(Span*Span+Top*Top-Fore*Fore)/(2.*Span);
        const auto N=(Pole-Axis*FVector::DotProduct(Axis,Pole)).GetSafeNormal();
        return A+Axis*Along+N*std::sqrt(std::max(0.,Top*Top-Along*Along));
    };
    if(Model(70,Hips,Turn))
    {
        Model(71,Hips,Turn);
        Model(72,Hips,Base);
    }
    else Part(Hips+Turn.RotateVector({0.,0.,24.}),{42.,32.,60.},0xfca31b,Turn,2);
    for(double S:{-1.,1.})
    {
        const auto& Leg=Stance[S>0.?1:0];
        const auto Foot=Leg.Sole,Ankle=Leg.Ankle,Hip=Hips+Across*(S*10.);
        const auto Knee=Bend(Hip,Ankle,F+Across*(S*.42),45.,45.);
        if(Model(S>0.?76:77,Foot,Leg.Shoe))
        {
            Model(S>0.?73:74,Knee,FRotationMatrix::MakeFromZX(Hip-Knee,Across).ToQuat(),{1.,1.,(Hip-Knee).Size()/43.6});
            Model(75,Ankle,FRotationMatrix::MakeFromZX(Knee-Ankle,Across).ToQuat(),{1.,1.,(Knee-Ankle).Size()/43.6});
            Model(86,Knee,FRotationMatrix::MakeFromZX(Hip-Ankle,Across).ToQuat());
        }
        else
        {
            Beam(Hip,Knee,16.,Dark,true);
            Beam(Knee,Ankle,13.,Dark,true);
            Part(Foot+Up*6.,{12.,24.,12.},Rim,Base,2);
        }
        const auto Grip=S<0.?Left:Right;
        const auto Socket=Hips+Turn.RotateVector({S*19.68,.74,45.46});
        const auto ForwardPalm=FRotationMatrix::MakeFromXY(F,-Across).ToQuat();
        // Tuck the wrists to clear the van frame, then let the elbows
        // spread as the load comes out. The grip itself stays on the loop.
        const auto SidePalm=FRotationMatrix::MakeFromXY(-Across*S,-F*S).ToQuat()*
            FQuat(FVector::RightVector,1.08+.31*Free+.215*DoorReach);
        const auto Palm=FQuat::Slerp(ForwardPalm,SidePalm,std::max(Hold,Free));
        const auto Wrist=Grip+Palm.RotateVector({-9.97,-S*.69,2.38});
        const auto ReachArm=Wrist-Socket;
        const auto Shoulder=Socket+ReachArm.GetSafeNormal()*std::clamp(ReachArm.Size()-58.,0.,3.2);
        // The trailing elbow folds first as the hips start to turn.
        const double Spread=.77+.28*Hold*(1.-DoorReach)-(.43+(S<0.?.30:.08)*Low)*Free;
        const auto Elbow=Bend(Shoulder,Wrist,Across*(S*Spread)-Up*.68-F*.42,31.8,27.7);
        if(Model(78,Elbow,FRotationMatrix::MakeFromZX(Shoulder-Elbow,Across*S).ToQuat(),{1.,1.,(Shoulder-Elbow).Size()/31.8}))
        {
            Model(79,Wrist,FRotationMatrix::MakeFromZX(Elbow-Wrist,Across).ToQuat(),{1.,1.,(Elbow-Wrist).Size()/27.7});
            const auto Back=Palm*FQuat(Up,UE_PI);
            const auto Fore=FQuat::FindBetweenNormals(Back.GetAxisX(),(Elbow-Wrist).GetSafeNormal())*Back;
            Model(80,Wrist-Back.GetAxisX()*.25,FQuat::Slerp(Back,Fore,.83),{1.05,1.035,1.044});
            if(!Parcel || !CourierGlove(Grip,Palm,S,Parcel->Open,Parcel->Unhook))
            {
                Model(S<0.?81:83,Grip,Palm);
                Model(S<0.?82:84,Grip,Palm);
            }
        }
        else
        {
            Beam(Shoulder,Elbow,13.,Dark,true);
            Beam(Elbow,Wrist,10.,Iron,true);
            Part(Grip,{14.,10.,10.},Rubber,Palm,2);
        }
    }
    const auto Neck=Hips+Turn.RotateVector({0.,1.2,52.4});
    const auto GazeRot=Base*FQuat(Up,-.39*Looking)*FQuat(FVector::ForwardVector,
        -.35-.32*Low-.04*std::cos(Time*8.)+.16*Walk);
    const auto NeckRot=FQuat::Slerp(Turn,GazeRot,.39);
    const auto Head=Neck+NeckRot.RotateVector({0.,.32,5.12})+GazeRot.RotateVector({0.,2.42,9.33});
    if(HasModel(99) && HasModel(100) && HasModel(101) && HasModel(102))
    {
        const auto Rel=(GazeRot.Inverse()*NeckRot).GetNormalized();
        OperatorNeck=FLinearColor(float(Rel.X),float(Rel.Y),float(Rel.Z),float(Rel.W));
        for(int I=99;I<=102;++I)Model(I,Head,GazeRot);
        for(int I=42;I<=45;++I)Model(I,Head,GazeRot);
        OperatorExpression(Head,GazeRot,.325+.35*Time,.16+.59*Walk,.33*Looking);
    }
    else
    {
        Beam(Neck,Head,11.,0xc08769,true);
        Part(Head,{18.,21.,23.},0xc08769,GazeRot,2);
        Part(Head+Up*9.,{24.,27.,11.},Gold,GazeRot,2);
    }
}

static FVector UpgradeVanOrigin(double T,const solartruck::Landing& Pad={})
{
    const double Travel=1260.+Pad.Y-solartruck::Landing{}.Y;
    return FVector(Pad.TruckX,-1412.+Travel*solarmotion::ParcelPath::arrival(T),.5);
}
static FVector UpgradeParcel(const solar::Build& B,const solar::UpgradeOffer& Offer,double T,
                             const solartruck::Landing& Pad)
{
    const auto Van=UpgradeVanOrigin(T,Pad);
    const solarmotion::ParcelPath Path(T);
    const double Walk=Path.Walk;
    const double Half=UpgradeBoxDepth(Offer)*.5;
    const auto Gate=UpgradeGround(B,Pad);
    const auto Facing=FQuat(FVector::UpVector,(1.-Path.Turn)*UE_PI).RotateVector(FVector::ForwardVector);
    const auto Pivot=Van+FVector(Path.pivot-Path.draw()*(1.-Path.Pull),Path.doorY,61.5);
    auto Pos=FMath::Lerp(Pivot+Facing*Path.radius(Half),Gate,Walk);
    const auto Travel=Gate-Van;
    const int Steps=Path.steps(FVector(Travel.X-Path.start(Half),Travel.Y-Path.doorY,0.).Size2D());
    const double Height=72.-std::max(0.,UpgradeBoxHeight(Offer)-45.)*.5;
    const double Bob=1.5*std::sin(Walk*UE_PI)*std::sin(Walk*2.*Steps*UE_PI);
    Pos.Z=FMath::Lerp(Van.Z+61.5,ParcelGrade(B,Pos.X)+Height+Bob,solarmotion::ParcelTake::raise(T));
    Pos.Z=FMath::Lerp(Pos.Z,Gate.Z,solarmotion::ParcelTake::lower(T));
    return Pos;
}

static FVector UpgradeParcel(const solar::Build& B,const solar::UpgradeOffer& Offer,double T)
{
    const auto Pad=solartruck::UpgradeLanding(B,Offer);
    return Pad.pickup?UpgradeGround(B,Pad):UpgradeParcel(B,Offer,T,Pad);
}

void UpgradeVan(const solar::Game& G,double T,double Depart=0.)
{
    using namespace solarpaint;
    const auto& O=G.upgrade.offer;
    const auto Pad=solartruck::UpgradeLanding(G.cfg,O);
    if(Pad.pickup)
    {
        PickupOrder(G.cfg,O,Pad);
        return;
    }
    const auto V=UpgradeVanOrigin(T,Pad);
    const double Slide=UpgradeEase(T,.225,.303);
    const double StandOff=UpgradeEase(T,.225,.25);
    auto Slab=[&](double X,double Y,double Z,double D,double W,double H,int Ink){
        Part(V+FVector(X,Y,Z),{D,W,H},Ink);
    };
    constexpr int Paint=0xe7e9e9, Stripe=0x187883, Accent=0x57b8b2;
    // Keep the frame between the wheel wells. The old full-width slabs
    // cut through both rear tyres and both front rims.
    Slab(0.,70.,46.,132.,458.,24.,Graphite);
    Slab(0.,16.,59.,132.,345.,5.,Iron);
    Slab(-90.,16.,139.,7.,345.,134.,Paint);
    Slab(-86.,16.,128.,1.,326.,132.,0x727d82);
    for(double Y:{-110.,-37.,36.,109.})Slab(-84.,Y,128.,3.,5.,132.,Iron);
    for(double Z:{101.,151.}){
        Slab(-82.,16.,Z,2.,326.,6.,Alloy);
        Slab(-80.9,16.,Z,1.,326.,2.,Graphite);
    }
    Slab(0.,-153.,131.,184.,7.,150.,Paint);
    Slab(0.,184.,131.,184.,7.,150.,Paint);
    Slab(0.,14.,206.,186.,344.,9.,Paint);
    Slab(0.,222.,92.,132.,127.,75.,Paint);
    Slab(0.,226.,154.,179.,79.,57.,Glass);
    Slab(0.,223.,187.,185.,109.,9.,Paint);
    const FQuat Rake(FVector::ForwardVector,.34);
    Part(V+FVector(0.,278.,156.),{173.,7.,66.},Glass,Rake);
    Slab(0.,290.,94.5,132.,46.,61.,Paint);
    Slab(0.,290.,116.,185.,46.,17.,Paint);
    Part(V+FVector(0.,295.,125.),{179.,34.,2.4},Paint,FQuat(FVector::ForwardVector,-.09));
    Slab(0.,291.,128.,167.,5.,3.,Graphite);
    Slab(0.,305.,73.,184.,21.,34.,Dark);
    Slab(0.,305.,53.,179.,20.,6.,Graphite);
    Slab(0.,315.5,73.,107.,2.,28.,Graphite);
    Slab(0.,314.,101.,87.,3.,20.,Graphite);
    for(double Z:{95.,102.,109.})Slab(0.,316.,Z,84.,1.4,1.3,Iron);
    Slab(0.,317.,74.,54.,2.,11.,White);
    Slab(-24.,318.2,74.,5.,.6,11.,Blue);
    Slab(0.,-158.,44.,186.,8.,18.,Graphite);
    for(double S:{-1.,1.})
    {
        const double X=S*79.;
        // The middle sill is also the doorstep. It ends under the
        // narrow door tracks so the 65 cm carton clears the threshold.
        Slab(X,-142.5,53.,26.,27.,39.,Paint);
        Slab(X,77.,46.,26.,259.,24.,Graphite);
        Slab(X,77.,59.,26.,259.,5.,Iron);
        Slab(X,289.,81.,26.,12.,50.,Paint);
        Slab(X,299.,98.,26.,25.,19.,Paint);
        Slab(X,195.5,68.,25.7,23.,16.,Paint);
        Slab(X,234.,100.,26.,100.,54.,Paint);
        Slab(92.6*S,226.,126.,2.,82.,3.,Rubber);
        Slab(92.6*S,189.,151.,2.,7.,54.,Rubber);
        Slab(S*90.,216.,154.,4.,5.,57.,Paint);
        Part(V+FVector(S*89.,278.,156.),{7.,8.,66.},Paint,Rake);
        Slab(S*93.,206.,113.,2.,15.,4.,Graphite);
        Slab(S*97.,261.,138.,17.,6.,4.,Iron);
        Slab(S*105.,261.,149.,9.,14.,21.,Graphite);
        Slab(S*105.,253.8,150.,7.4,.8,17.,Alloy);
        Slab(S*66.,314.,103.,39.,4.,14.,Graphite);
        Slab(S*64.,316.,103.,32.,2.,9.,0xf7ecc7);
        Slab(S*66.,316.,109.,39.,2.,1.5,White);
        Slab(S*83.,316.,103.,5.,2.,10.,Gold);
        Slab(S*71.,315.5,74.,26.,2.8,11.,Graphite);
        Slab(S*71.,317.,74.,18.,1.4,6.,Alloy);
        Beam(V+FVector(61.*S,292.,125.),V+FVector(15.*S,292.,130.),1.8,Rubber,true);
        Slab(S*82.,-157.,103.,11.,5.,35.,0xaa291f);
        Slab(S*82.,-160.,110.,10.,2.,5.,Gold);
        Slab(S*82.,-160.,102.,10.,2.,4.,White);
        Slab(S*38.,-157.,140.,75.,1.,109.,Iron);
        Slab(S*38.,-157.7,140.,73.,1.,107.,Paint);
        for(double Y:{-91.,245.})
        {
            // Fixed arch trim follows the shoulder with a visible gap;
            // the wheel rotates only as far as the van actually travels.
            Slab(S*66.,Y,53.,3.,79.,48.,Graphite);
            for(int I=-4;I<=4;++I)
            {
                const double Delta=I*8.6;
                const double Lintel=34.+FMath::Sqrt(38.9*38.9-Delta*Delta);
                Slab(X,Y+Delta,(76.+Lintel)*.5,25.8,8.6,76.-Lintel,Paint);
                const double A=I*UE_PI/9.;
                Part(V+FVector(S*92.,Y+38.*std::sin(A),34.+38.*std::cos(A)),
                    {5.,13.6,4.6},Graphite,FQuat(FVector::ForwardVector,-A));
                Part(V+FVector(S*78.5,Y+38.*std::sin(A),34.+38.*std::cos(A)),
                    {22.,13.5,2.5},Graphite,FQuat(FVector::ForwardVector,-A));
            }
            auto RimAt=[&](double D){return V+FVector(S*D,Y,34.);};
            Beam(RimAt(68.),RimAt(93.),68.,Rubber,true);
            Beam(RimAt(92.),RimAt(94.6),64.,Graphite,true);
            Beam(RimAt(94.5),RimAt(95.2),50.,Rubber,true);
            Beam(RimAt(95.),RimAt(96.),44.,Alloy,true);
            Beam(RimAt(96.),RimAt(96.8),33.,Iron,true);
            Beam(RimAt(96.8),RimAt(97.9),13.,Zinc,true);
            for(int J=0;J<6;++J)
            {
                const double A=V.Y/34.+J*UE_PI/3.;
                const auto D=FVector(0.,std::sin(A),std::cos(A));
                Beam(RimAt(96.7)+D*13.,RimAt(97.2)+D*13.,6.1,Graphite,true);
                Beam(RimAt(96.7)+D*9.,RimAt(97.7)+D*9.,2.8,Alloy,true);
            }
        }
        const double Y=S<0.?-108.:115.,L=S<0.?94.:138.;
        Slab(90.,Y,139.,7.,L,134.,Paint);
        Slab(90.,S<0.?-56.:115.,67.,7.,S<0.?10.:L,12.,Paint);
        Slab(94.,Y,103.,1.,L,21.,Stripe);
        Slab(94.,Y,118.,1.,L,4.,Accent);
    }
    Slab(94.,-107.,181.,1.3,92.,2.6,Iron);
    Slab(-94.,16.,103.,1.,344.,21.,Stripe);
    Slab(-94.,16.,118.,1.,344.,4.,Accent);
    Slab(90.,-7.,202.,7.,108.,9.,Paint);
    Slab(89.,-7.,59.8,5.6,107.,3.2,Rubber);
    Slab(91.8,-7.,59.8,.4,104.,1.8,Gold);
    for(double Y:{-61.,46.})Slab(89.,Y,129.5,6.,2.,136.,Rubber);
    const double DoorX=95.+5.*StandOff,DoorY=-7.-96.*Slide;
    Slab(DoorX,DoorY,129.9,6.,108.,142.8,Paint);
    Slab(DoorX+3.4,DoorY,103.,1.,108.,21.,Stripe);
    Slab(DoorX+3.4,DoorY,118.,1.,108.,4.,Accent);
    Slab(DoorX+4.1,DoorY+34.,135.,2.2,15.,4.,Graphite);
    const auto BoxAt=UpgradeParcel(G.cfg,O,T,Pad);
    // Pivot the load with the courier. Using the carton frame for both
    // palms keeps them on its sides for the entire half-turn.
    const solarmotion::ParcelPath Route(T);
    const double Turn=Route.Turn;
    const auto CartonQ=FQuat(FVector::UpVector,(1.-Turn)*UE_PI);
    const double Extended=UpgradeEase(T,.329,.367)*(1.-UpgradeEase(Depart,.043,.19));
    UpgradeCarton(BoxAt,CartonQ,O,0.,Extended);
    if(T<.225)return;
    const double Walk=Route.Walk,Lower=solarmotion::ParcelTake::lower(T);
    const double Pull=Route.Pull,Approach=UpgradeEase(T,.303,.342);
    const auto Facing=CartonQ.RotateVector(FVector::ForwardVector);
    const auto Side=FVector(Facing.Y,-Facing.X,0.);
    const double Half=UpgradeBoxDepth(O)*.5;
    const auto Grip=BoxAt-Facing*(Half-12.)+FVector(0.,0.,StrapHeight(UpgradeBoxHeight(O)));
    const double Span=UpgradeBoxWidth(O)*.5+StrapOffset(Extended);
    const auto GripLeft=Grip-Side*Span,GripRight=Grip+Side*Span;
    FCourierMove Delivery;
    Delivery.Hold=UpgradeEase(T,.315,.364)*(1.-UpgradeEase(Depart,.065,.19));
    Delivery.Turn=std::sin(Turn*UE_PI);
    Delivery.Lower=Lower;
    Delivery.Door=1.-UpgradeEase(Pull,.17,.42);
    if(T<Route.take)
    {
        Delivery.Progress=T<.303?Slide:Approach;
        Delivery.Travel=T<.303?FVector(0.,-66.,0.):FVector(-17.,41.+Route.doorY,0.);
    }
    else if(T<Route.first)
    {
        Delivery.Progress=Pull;
        Delivery.Travel=FVector(Route.draw(),0.,0.);
        Delivery.Steps=-2;
    }
    else if(T<Route.last) Delivery.Pivot=Turn;
    else if(Depart==0.)
    {
        Delivery.Progress=Walk;
        const auto Path=UpgradeGround(G.cfg,Pad)-V;
        Delivery.Travel=FVector(Path.X-Route.start(Half),Path.Y-Route.doorY,0.);
        Delivery.Steps=Route.steps(Delivery.Travel.Size2D());
    }
    auto Feet=FMath::Lerp(V+FVector(145.,25.-66.*Slide,0.),
        BoxAt-Facing*(Half+38.+6.*Lower),Approach);
    Feet.Z=ParcelGrade(G.cfg,Feet.X);
    if(Depart>0.){
        // The driver clears the carton with a left turn, then follows
        // the diagonal back to the original exit point.
        const auto Exit=FVector(-255.,126.,0.);
        const auto Way=Exit+FVector(Route.heel+10.,0.,0.);
        Delivery.ReturnAngle=std::atan2(Way.Y,Way.X);
        const solarmotion::ParcelRelease Release(Depart);
        const double TurnBack=Release.Turn;
        const double Angle=TurnBack*Delivery.ReturnAngle;
        const auto Direction=FVector(std::cos(Angle),std::sin(Angle),0.);
        const double Out=Release.Walk;
        Delivery.Travel=Way.GetSafeNormal()*(Way.Size2D()-Route.heel);
        Delivery.Progress=Out;
        Delivery.Steps=5;
        Delivery.Pivot=TurnBack<1.?TurnBack:-1.;
        Delivery.Turn=-.64*std::sin(TurnBack*UE_PI);
        const double Pace=(TurnBack*2.+Out*Delivery.Steps)*UE_PI;
        Feet+=Direction*(Route.heel+10.*(1.-TurnBack))-FVector(Route.heel+10.,0.,0.)+Delivery.Travel*Out;
        Feet.Z=ParcelGrade(G.cfg,Feet.X);
        const double StrideOut=UpgradeEase(Out,0.,.25);
        const double SpanFree=23.+10.*UpgradeEase(TurnBack,0.,.08)*(1.-StrideOut);
        const auto Swing=FVector(Direction.Y,-Direction.X,0.)*SpanFree+
            Direction*((5.+6.*StrideOut)*std::sin(Pace));
        const auto Waist=Feet+FVector::UpVector*(77.+std::sin(Pace*2.));
        const double Free=Release.Free;
        Delivery.Open=Release.Open;
        Delivery.Unhook=Release.Thumb;
        const auto Lift=FVector::UpVector*(11.*Release.Lift);
        Delivery.Free=Free;
        // Transfer weight out of the squat over the first two pivot steps.
        // Pulling the hands back to the waist must not also snap the hips up.
        const double Rise=UpgradeEase(std::sqrt(Depart),.068,.616);
        Delivery.RecoverySquat=(1.-UpgradeEase(Grip.Z-Feet.Z,21.,100.))*(1.-Rise);
        const auto Away=Side*(8.*Release.Away);
        // Let the trailing wrist rise with the hips. The leading glove
        // clears its knee forward, then lifts as that knee swings around.
        const double Arc=4.*Free*(1.-Free);
        const auto Trailing=FMath::Lerp(GripLeft+Lift-Away,Waist-Swing,Free)
            -(Facing*16.+Side*14.)*Arc-FVector::UpVector*(24.*Free*Delivery.RecoverySquat);
        const auto Leading=FMath::Lerp(GripRight+Lift+Away,Waist+Swing,Free)
            +(Facing*11.+Side*1.25)*Arc+FVector::UpVector*(4.*Arc+20.*Free*TurnBack*(1.-TurnBack));
        ParcelCourier(Feet,Direction,Trailing,Leading,Free*UpgradeEase(Depart,.12,.28),Pace,T+Depart,false,&G.cfg,&Delivery);
        return;
    }
    const auto Handle=V+FVector(DoorX+7.,DoorY+34.,135.);
    const auto Other=V+FVector(126.,49.-66.*Slide,94.);
    const auto Left=FMath::Lerp(Handle,V+FVector(120.,-37.2,92.),Approach);
    const auto Right=FMath::Lerp(Other,V+FVector(120.,35.2,92.),Approach);
    const solarmotion::ParcelTake Take(T);
    Delivery.Open=Take.Open;
    Delivery.Unhook=Take.Thumb;
    const double Pace=(Pull*2.+Turn*3.+Walk*Delivery.Steps)*UE_PI;
    const double Weight=.43*std::sin(UE_PI*Pull)+.56*std::sin(UE_PI*Turn)+std::sin(UE_PI*Walk);
    ParcelCourier(Feet,Facing,FMath::Lerp(Left,GripLeft,Take.Left),FMath::Lerp(Right,GripRight,Take.Right),
        Weight,Pace,T,false,&G.cfg,&Delivery);
}

// An independent rear mast holds the original unit. The wheeled carriage
// travels parallel to the row, leaving the front of the rack unobstructed.
static constexpr double UpgradeBayY=124.;
static FVector ServiceBridge(FVector Base,int Dock,double Span)
{
    return Base+FVector(3.,Span*.5,Dock==2?20.:39.);
}
static FVector ServicePort(const solar::Game& G)
{
    const auto& O=G.upgrade.offer;
    const auto Ground=UpgradeGround(G.cfg,solartruck::UpgradeLanding(G.cfg,O));
    const auto Hub=ServiceBridge(Ground+FVector(0.,UpgradeBayY,16.),O.dock,UpgradeSpacing(G.cfg,O));
    return Hub+UpgradePort(O.dock,O.newDock()?G.upgrade.links:O.station);
}
static double UpgradeHalfWidth(int Unit)
{
    switch(Unit)
    {
        case 0:return 13.05;
        case 1:return 16.55;
        case 3:return 19.65;
        case 5:case 6:return 26.;
        case 7:return 12.75;
        case 16:return 14.75;
        case solar::solarbankMaxUnit:return solar::maxbank::width*.5;
        case solar::Sun500::id: case solar::Sun500::pro:return solar::Sun500::width*.5;
        case solar::Flow2400::id:return solar::Flow2400::width*.5;
        default:return 22.65;
    }
}

struct FUpgradeLiftPose
{
    double Take,Traverse,Lower,Lock,Release;
    explicit FUpgradeLiftPose(double T):
        Take(UpgradeEase(T,.06,.33)),Traverse(UpgradeEase(T,.33,.64)),
        Lower(UpgradeEase(T,.65,.76)),Lock(UpgradeEase(T,.76,.88)),
        Release(UpgradeEase(T,.88,1.)) {}
    double HeadRise(double Pitch) const
    {
        // Only the incoming height and the running clearance. The carton
        // height is irrelevant once its walls have been laid flat.
        return (Pitch+10.)*Take-10.*Lock;
    }
    FVector Load(FVector From,FVector To) const
    {
        auto Result=FMath::Lerp(From,To,Traverse);
        // Keep the head in its own lane until its side terminals have
        // passed the dock still standing in the adjoining insert.
        Result.X=FMath::Lerp(From.X,To.X,UpgradeEase(Traverse,.58,1.));
        Result.Z=FMath::Lerp(From.Z,To.Z+5.,Take)-5.*Lower;
        return Result;
    }
};

void UpgradeLift(FVector Ground,FVector Load,double HalfWidth,bool Mobile,
                 double Release,double Forks,double MastHeight)
{
    using namespace solarpaint;
    constexpr int Enamel=0xd88d22, Roll=0x343d43, Steel=0x78858e;
    // The movable carriage approaches from the front. Its rails can
    // pass the fixed rear mast while that mast holds the original head.
    const double Sign=Mobile?-1.:1.;
    const auto X=FVector::ForwardVector*Sign,Y=FVector::RightVector,Z=FVector::UpVector;
    const double H=Load.Z-Ground.Z;
    // The inside wheels run beyond the unfolded end of the parcel.
    const double Offset=Mobile?106.:30.;
    const double Column=Ground.X+Sign*Offset;
    const auto Foot=FVector(Column,Load.Y,Ground.Z);
    const auto Root=Foot+Z*(H+7.);
    const double TipOffset=Mobile?1.:15.;
    const double Link=Sign*(Column-Load.X)+TipOffset;
    const double Reach=Release*std::max(0.,Link-17.);
    // Keep the telescopic rails outside the side terminals. Only the
    // short padded shoes close on the cabinet, forward of the sockets.
    // Open fully before retracting so the tips never sweep the fascia.
    const double Jaw=HalfWidth+6.4+5.*UpgradeEase(Release,0.,.20);
    const double Slide=Reach*UpgradeEase(Release,.21,.49);
    const double Tip=Load.X+Sign*(Slide-TipOffset);
    const double Length=Link-Slide;
    if(Mobile)
    {
        Part(Foot+Z*10.,{25.,53.,5.},Roll);
        Part(Foot+X*6.+Z*20.,{12.,38.,17.},Enamel);
        for(double S:{-1.,1.})
        {
            Part(Foot-X*8.+Y*(S*23.)+Z*8.5,{39.,5.,4.},Steel);
            for(double A:{-24.,9.})
            {
                const auto Axle=Foot+X*A+Y*(S*23.)+Z*4.;
                Beam(Axle-X*2.,Axle+X*2.,8.,Rubber,true);
                Beam(Axle-X*2.35,Axle+X*2.35,4.,Zinc,true);
            }
        }
        // Side tiller and thumb switch. The operator travels next to the
        // mast and never holds the mass of the battery in their hands.
        const auto Grip=Foot+FVector(15.*Sign,29.,89.);
        Beam(Foot+FVector(3.*Sign,16.,25.),Grip,3.8,Iron,true);
        Beam(Grip-Y*16.,Grip+Y*16.,3.8,Rubber,true);
        Part(Grip+Z*2.,{9.,6.,4.},Enamel);
        Part(Grip+Z*4.,{4.,3.,1.4},Mint);
    }
    else
    {
        Part(Foot+Z*1.6,{16.,41.,3.2},Dark);
        for(double S:{-1.,1.})Beam(Foot+Y*(17.*S)+Z*2.,Foot+Y*(S*6.)+Z*31.,3.,Steel);
    }
    for(double S:{-1.,1.})
    {
        const auto A=Foot+Y*(6.*S);
        Part(A+Z*(MastHeight*.5),{5.7,4.7,MastHeight},Iron);
        Part(A-X*3.+Z*(MastHeight*.5),{.8,2.,MastHeight-2.},Alloy);
    }
    Part(Foot+Z*MastHeight,{7.,18.,4.},Enamel);
    Beam(Foot+Z*4.,Foot+Z*(H*.52),5.4,Dark,true);
    Beam(Foot+Z*(H*.52),Root,3.6,Alloy,true);
    Part(Root,{8.,Jaw*2.+4.,6.},Steel);
    for(double S:{-1.,1.})
    {
        const auto A=Root+Y*(S*Jaw);
        const auto Nose=FVector(Tip,A.Y,A.Z);
        Part((Nose+A)*.5,{Length,3.5,4.4},Enamel);
        if(Length>24.)Part(A-X*(Length*.28),{Length*.57,4.8,5.7},Iron);
        Part(Nose+X*8.-Y*(S*1.5),{16.,7.7,9.},Enamel);
        Part(Nose+X*8.-Y*(S*5.7),{15.,1.5,7.},Rubber);
        Part(Nose+X*.5-Y*(S*1.2),{2.1,7.8,7.5},Enamel);
        Beam(Nose-X*.9,Nose+X*.6,2.1,Iron,true);
        if(Mobile && Forks>.001)
        {
            // Each toe folds out from below the cabinet before it seats.
            const auto Axis=Nose+X*5.-Y*(S*3.)-Z*7.7;
            Part(Axis+Z*3.9,{4.2,3.3,6.7},Enamel);
            Part(Axis-Y*(S*Forks*5.2),{19.,10.4*Forks,1.35},Enamel);
        }
    }
}

// Match the replacement van's clock. In the 12 s delivery the last 2.28 s
// belong to the hands and the driver, with the carton already at rest.
static constexpr double ParcelLanded=.81;

// Work zone on the same paving at which the pallet jack comes to rest.
// The installation sample is framed separately. Equipment() draws the
// commissioned system at its actual mount in the normal world.
void UpgradeScene(const solar::Game& G,double Progress)
{
    using namespace solarpaint;
    using Phase=solar::UpgradePhase;
    const auto& B=G.cfg;
    const auto& U=G.upgrade;
    const auto& O=U.offer;
    const auto Stage=U.phase;
    if(Stage==Phase::Idle || Stage==Phase::Mail || Stage==Phase::Done || !O.valid())
    {
        // The indoor appliance is intentionally absent from an exterior
        // cutaway. Show the same installation on the inspection pad here.
        if(solar::Build::indoor(B.unitAnchor().face))
        {
            auto Preview=G;
            const auto Place=solartruck::UpgradeLanding(B,false);
            const auto Center=UpgradeGround(B,Place);
            PickupBay(Place,Center);
            Preview.cfg.mount={solar::Face::Ground,Center.X,Center.Y};
            Equipment(Preview,true);
            if(solar::routing::solix(B))SolixCutaway(Preview.cfg,B.count);
        }
        return;
    }
    const double T=std::clamp(Progress,0.,1.);
    if(Stage==Phase::Delivery)
    {
        if(O.pallet())Freight(B,G.receipt,T,0.,&O);
        else UpgradeVan(G,std::min(1.,T/ParcelLanded),UpgradeEase(T,ParcelLanded,1.));
        return;
    }
    const auto Up=FVector::UpVector,Side=FVector::RightVector,F=FVector::ForwardVector;
    const auto Pad=solartruck::UpgradeLanding(B,O);
    const auto Ground=UpgradeGround(B,Pad);
    PickupBay(Pad,Ground);
    const auto BoxAt=Ground+Up*(O.pallet()?12.:0.);
    const bool Pair=O.pair(),Extra=O.expansion(),Swap=!Pair && !Extra;
    const int Active=O.station;
    const int Total=B.stationCount()+int(Pair);
    const int Dock=Pair?O.dock:B.dock;
    const double Pitch=UpgradeAddedHeight(O);
    const double Existing=Extra?UpgradeStack(B,Active):0.;
    auto Amount=[&](Phase P){return Stage>P?1.:Stage<P?0.:T;};
    const double Open=Amount(Phase::Unpack),Isolate=UpgradeEase(Amount(Phase::Isolate),.22,.66);
    const double Remove=UpgradeEase(Amount(Phase::Remove),0.,.9),Place=Amount(Phase::Place);
    const FUpgradeLiftPose Lift(Place);
    const double Test=Amount(Phase::Test);
    const bool On=Isolate<.45 || Test>.7;
    const double Links=Stage>Phase::Reconnect?O.connections():Stage<Phase::Reconnect?0.:
        U.links+UpgradeEase(T,.09,.82);
    const double Span=UpgradeSpacing(B,O);
    const auto Base=Ground+FVector(0.,UpgradeBayY,16.);
    // The serviced station faces the loading lane, so a sliding battery
    // never passes through another tower, even for the middle station.
    auto Bay=[&](int S){return Base+Side*(Span*(S==Active?0:S<Active?S+1:S));};
    const auto Main=Base+Up*(Existing+(Extra?Lift.HeadRise(Pitch):0.));
    const auto Return=Base+Side*74.;
    const auto OldPos=FMath::Lerp(Base,Return,Remove)+Up*(34.*std::sin(UE_PI*Remove));
    const auto Start=BoxAt+FVector(UpgradeLoadX(O),0.,2.6);
    const auto Target=Base+Up*Existing+F*(Extra?UpgradePackX(O.unit,O.pack):0.);
    const auto NewPos=Lift.Load(Start,Target);
    const auto Bridge=ServiceBridge(Base,Dock,Span);
    // Wait until the loading lane clears, lift past the top of the new
    // stack and only lower the hub once it is above its own bracket.
    const auto BoxDock=BoxAt+UpgradeDockInBox(Dock);
    const double TransferZ=std::max(Base.Z+Pitch+UpgradeHeight(O.unit)+30.,Bridge.Z+28.);
    auto DockPos=FMath::Lerp(BoxDock,Bridge,UpgradeEase(Place,.67,.89));
    DockPos.Z=FMath::Lerp(FMath::Lerp(BoxDock.Z,TransferZ,UpgradeEase(Place,.52,.67)),
                          Bridge.Z,UpgradeEase(Place,.89,.96));

    if(O.pallet())UpgradeSkid(Ground,FQuat(Up,.5*UE_PI));
    UpgradeCarton(BoxAt,FQuat::Identity,O,Open);
    auto Sample=[&](int Unit,FVector At,bool Power){
        const FUpgradeSample Piece{Unit,At,FQuat::Identity,Power};
        Equipment(G,true,&Piece);
    };
    // Draw the exposed connector only while the matching recess in the
    // head is clear of it. The B500's raised socket is 4.15 cm high.
    const double Contact=O.pack==solar::Sun500::pack?.57:.70;
    UpgradeIncoming(O,NewPos,Test>.70,Lift.Lock<Contact);
    if(!Extra)Sample(O.unit,NewPos+Up*Pitch,Test>.70);
    if(O.newDock())UpgradeDock(DockPos,FQuat::Identity,Dock,Links,Test>.7);
    if(O.newDock() && Stage==Phase::Place)UpgradeDockLift(DockPos,Dock,Place);

    auto Platform=[&](FVector A){
        Part(A-Up*1.1,{44.,UpgradeWideCarton(O) || B.maxDocked()?72.:60.,2.2},Zinc);
        for(double J:{-1.,1.})
        {
            Part(A+FVector(0.,J*19.,-8.8),{38.,4.,13.2},Dark);
            Part(A+FVector(0.,J*19.,-15.35),{42.,6.,1.3},Rubber);
        }
    };
    for(int S=0;S<Total;++S)
    {
        const auto Seat=Bay(S);
        Platform(Seat);
        if(Total>1){
            Part(Seat+FVector(-22.2,0.,-1.1),{.58,20.,2.2},UpgradeBand(S));
            for(int N=0;N<=S;++N)
                Part(Seat+FVector(-22.53,2.4*(N-.5*S),-1.1),{.16,1.3,1.5},Graphite);
        }
        if(S>=B.stationCount() || Swap)continue;
        if(B.solarbankMax()){
            // Unlock the old stack before lifting, then secure the new
            // top and (where required) the third battery before testing.
            const int Packs=B.packs+(Lift.Take>0.?O.newPacks():0);
            SolarMaxSupport(Seat,FQuat::Identity,false,Packs,false,0.,Lift.Take==0. || Lift.Lock>=1.);
        }
        UpgradeStackPieces(B,S,Seat,FQuat::Identity,On);
        const auto Head=S==Active?Main:Seat+Up*UpgradeStack(B,S);
        Sample(B.stationUnit(S),Head,On);
        if(B.paired())UpgradeCable(Head,FQuat::Identity,B.stationUnit(S),Bridge,Dock,S,1.,true);
    }
    if(Total>1)
    {
        UpgradeTrunk(Base-Up*16.,FQuat::Identity,-19.,Span*(Total-1)+19.,false,true);
        if(B.paired())UpgradeDock(Bridge,FQuat::Identity,Dock,B.stationCount()+(Pair?Links:0.),On);
        if(Dock!=2)
        {
            Part(Bridge+FVector(16.,0.,-27.),{5.,8.,55.},Iron);
            Part(Bridge+FVector(16.,0.,-54.),{21.,25.,2.},Dark);
            const double Rear=Dock==0?11.1:4.65;
            Part(Bridge+FVector((16.+Rear)*.5,0.,0.),{16.-Rear,16.,12.},Zinc);
        }
    }

    if(Swap)
    {
        // A padded return crate stays on site until the test succeeds.
        Part(Return-Up*1.,{44.,58.,2.},0x9d6d3e);
        Part(Return-Up*9.,{43.,57.,14.},0xb78a58);
        // Keep the side openings clear while the fork toes retract.
        for(double S:{-1.,1.})for(double X:{-18.7,18.7})
            Part(Return+FVector(X,S*28.,3.),{5.6,2.,6.},0x9b6b3f);
        Part(Return+FVector(-21.7,0.,-9.),{.4,22.,9.},White);
        for(int I=-5;I<=5;++I)Part(Return+FVector(-22.,I*1.5,-9.),{.34,.62,5.6},Rim);
        ReturnMicro(B,OldPos);
    }
    if(Stage==Phase::Place || (Stage==Phase::Isolate && Extra))
    {
        if(Extra)
            UpgradeLift(Ground,Main,UpgradeHalfWidth(O.unit),false,1.-Isolate+Lift.Release,0.,
                Existing+Pitch+44.);
        if(Stage==Phase::Place)
        {
            const double Forks=UpgradeEase(Place,0.,.07)*(1.-UpgradeEase(Place,.625,.675));
            const double Release=UpgradeEase(Place,.76,.93);
            UpgradeLift(Ground,NewPos,UpgradeHalfWidth(O.unit),true,Release,Forks,
                Existing+std::max(94.,Pitch+39.));
        }
    }
    if(Stage==Phase::Remove){
        // Set the skids down, spread the jaws past both raised edges, then retract.
        const double OpenJaws=4.*UpgradeEase(T,.9,.943);
        UpgradeLift(Ground,OldPos+Up*ReturnForkGap,ReturnCarrierHalf+OpenJaws,true,UpgradeEase(T,.93,1.),
                    UpgradeEase(T,.0,.12)*(1.-UpgradeEase(T,.86,.98)),94.);
    }

    const auto Switch=Base+FVector(Swap?-29.:-9.,Total>1?Span+36.:UpgradeWideCarton(O)?58.:51.,18.);
    Part(Switch+FVector(4.,0.,-16.),{4.,6.,35.},Zinc);
    Part(Switch,{9.,12.,16.},0xd8dbda);
    Part(Switch-F*4.8,{1.7,7.,12.},Graphite);
    Part(Switch+FVector(-6.,0.,3.8-7.6*Isolate+7.6*UpgradeEase(Test,.3,.65)),{3.,6.,4.},On?Mint:Gold);

    // From unpacking onwards the player owns every step. Only the
    // selected lead moves when the player starts its connection.
    const auto From=Switch-F*8.;
    for(int I=0;I<O.connections();++I)
    {
        const double Plug=std::clamp(Links-I,0.,1.);
        const double Offset=8.*(I-.5*(O.connections()-1));
        // Use the simulator's separate service rail, never add sockets to
        // the front cover. A short side bracket serves a stack extension.
        const double RailZ=UpgradeHeight(O.unit)+3.6;
        const double Edge=UpgradeHalfWidth(O.unit);
        const int Linked=O.newDock()?I:Active;
        const auto Socket=Pair?Bridge+UpgradePort(Dock,Linked):
            Extra?Target+FVector(-18.,Edge+3.2,Pitch-3.4):Base+FVector(-20.,Offset,RailZ);
        if(Stage>=Phase::Reconnect && !Pair)
        {
            if(Swap && I==0)
            {
                Part(Base+FVector(-16.,0.,RailZ),{6.7,36.,3.1},Graphite);
                Part(Base+FVector(20.,0.,61.),{4.,34.,4.},Dark);
                for(double S:{-1.,1.})
                {
                    Part(Base+FVector(20.,S*12.,31.),{3.,3.,62.},Zinc);
                    Part(Base+FVector(2.,S*12.,RailZ),{36.,2.2,1.8},Iron);
                }
            }
            if(Extra)
            {
                Part(Socket+FVector(11.,0.,0.),{20.,3.4,3.8},Dark);
                Part(Socket+FVector(17.,-2.,0.),{6.,3.8,5.},Iron);
            }
            Beam(Socket+F*2.7,Socket+F*.6,4.7,Iron,true);
            Beam(Socket+F*.6,Socket,4.1,Graphite,true);
        }
        const auto Supply=Extra?Main+FVector(-7.,Edge,3.):Base+FVector(20.,Offset,61.);
        if(Stage>=Phase::Reconnect)
        {
            const auto Tip=Socket+FVector(-23.,0.,-12.)*(1.-Plug)+Up*(5.*std::sin(UE_PI*Plug));
            const auto Back=Tip-F*5.;
            if(Pair){
                const bool Incoming=Linked==Active;
                UpgradeCable(Incoming?NewPos+Up*Pitch:Bay(Linked)+Up*UpgradeStack(B,Linked),FQuat::Identity,
                    Incoming?O.unit:B.stationUnit(Linked),Bridge,Dock,Linked,Plug,true,I==U.links);
                continue;
            }
            UpgradeLead(Supply,Supply+FVector(-8.,0.,Swap?8.:-9.),Back+FVector(-12.,0.,Swap?12.:-11.),Back,1.51,Graphite);
            Beam(Back,Tip,3.8,Dark,true);
            Beam(Back+F*2.7,Back+F*3.6,4.1,Plug>.99?Mint:Gold,true);
            Beam(Tip,Tip+F*2.8,1.95,Alloy,true);
        }
    }
    if(Stage==Phase::Test)
    {
        const auto Reader=(Pair?Bridge:Base)+FVector(-36.,0.,Pair?0.:25.);
        Part(Reader,{5.,14.,21.},0xe6962c);
        Part(Reader-F*2.7,{.85,11.,17.},Graphite);
        Part(Reader+FVector(-3.3,0.,4.5),{.5,9.,5.},On?Mint:0x5c7767);
        for(int I=0;I<5;++I)Part(Reader+FVector(-3.64,-3.3+I*1.61,4.6),
            {.26,.8,.68+2.7*UpgradeEase(Test,I*.12,I*.12+.3)},Dark);
        Beam(Reader+FVector(-3.,0.,-4.),Reader+FVector(-4.,0.,-4.),5.7,Iron,true);
        UpgradeLead(Reader-Up*10.,Reader-Up*25.,From-F*19.,From,1.17,0xaa2e28);
    }
}

static void UpgradeCamera(const solar::Game& G,double Progress,FVector& Eye,FRotator& Look,FVector& Pivot,int Spot=-1,double Angle=0.)
{
    using Phase=solar::UpgradePhase;
    const auto& B=G.cfg;
    const auto& U=G.upgrade;
    const auto Stage=U.phase;
    const auto& O=U.offer;
    const double T=std::clamp(Progress,0.,1.);
    // The indoor inspection stand and its lens use the same fixed pad
    // even if the shop's empty offer would otherwise pick a smaller van.
    const bool Inspection=Stage==Phase::Idle || Stage==Phase::Mail || Stage==Phase::Done || !O.valid();
    const auto Pad=Inspection?solartruck::UpgradeLanding(B,false):solartruck::UpgradeLanding(B,O);
    const auto C=UpgradeGround(B,Pad);
    // FOV 52 degrees, centre corridor of the 1440-wide HUD.
    FVector Aim=C+FVector(22.,4.,88.);
    Eye=Aim+FVector(-397.,-142.,169.);
    if(Inspection)
    {
        auto View=B;
        if(solar::Build::indoor(B.unitAnchor().face))View.mount={solar::Face::Ground,C.X,C.Y};
        // Fit all installed towers, including a third head on the opposite
        // side of the original pair. Solve the perspective constraints at
        // all eight corners per tower, using the unobstructed HUD margins.
        const int MainCount=View.luna()?2:View.stationCount();
        const int Count=MainCount+int(View.hasACStore());
        double Left=0.,Right=0.,Top=73.;
        double Offset[4]{},Height[4]{};
        for(int S=0;S<Count;++S){
            Offset[S]=S==MainCount?View.acStoreOffset:View.stationOffset(S);
            Height[S]=S==MainCount?std::max(68.,solar::acrack::top+ACStoreHeight(View.acStore,View.packs)):
                (View.solarbankMax() || (View.maxDocked() && S==1))?View.equipmentHeight(S):
                View.luna() && S?View.lunaHeight()+4.:(S==0 || View.separateRacks()?76.:63.)+UpgradeStack(View,S);
            Left=std::min(Left,Offset[S]);
            Right=std::max(Right,Offset[S]);
            Top=std::max(Top,Height[S]);
        }
        // A single enclosure inspection keeps the full plinth and attached
        // packs in view. No changes to the order or the system geometry.
        const bool Single=Spot>=0 && Spot<Count;
        if(Single)
        {
            Left=Right=Offset[Spot];
            Top=Height[Spot];
        }
        const bool LevelAC=View.solarbankMaxACStore() && (!Single || Spot==MainCount);
        const double Mid=(Left+Right)*.5;
        Aim=solarpaint::P(LevelAC?View.acAt(0.,Mid-View.acStoreOffset,Top*.5):
            View.maxDocked() && Single && Spot==1?View.maxDockAt(0.,0.,Top*.5):View.unitAt(0.,Mid,Top*.5));
        if(LevelAC && !Single){
            const double Plinth=View.acAt(0.,0.,0.).z,Micro=View.unitPos().z;
            double High=Plinth+Height[MainCount];
            for(int S=0;S<MainCount;++S) High=std::max(High,Micro+Height[S]);
            Aim.Z=(std::min(Plinth,Micro)+High)*.5;
        }
        const double Pitch=std::max(0.,View.inclination(View.unitAnchor().face))*solar::rad;
        // On a terrace the railing and the modules are in front of the
        // cabinet. Keep the sight line inside or above that railing.
        const auto Focus=LevelAC?View.acStoreAnchor():View.unitAnchor();
        const bool Terrace=Focus.face==solar::Face::Terrace;
        const double Rise=Terrace?std::max(1.47,151./std::max(13.,Focus.u-24.)):
            (Single?.24:.37)+std::tan(Pitch);
        const double SideAngle=Single?std::tan(Angle*solar::rad):Terrace?.08:Count>1?-.22:-.38;
        const auto Direction=(solarpaint::P(View.unitAt(-1.,SideAngle,Rise))-
            solarpaint::P(View.unitAt(0.,0.,0.))).GetSafeNormal();
        const auto Side=FVector::CrossProduct(FVector::UpVector,-Direction).GetSafeNormal();
        const auto Up=FVector::CrossProduct(Direction,Side);
        double Distance=Single?122.:165.;
        for(int S=0;S<Count;++S)if(!Single || S==Spot)for(double X:{-23.,23.})for(double Y:{-30.,30.})for(double Z:{0.,Height[S]}){
            const bool Tower=S==MainCount && LevelAC;
            const bool MaxPeer=View.maxDocked() && S==1;
            const double Floor=(Tower || View.solarbankMax() || MaxPeer) && Z==0.?solar::maxbank::clearance(View.inclination(View.unitAnchor().face),X):0.;
            const auto Point=solarpaint::P(Tower?View.acAt(X,Y*solar::acrack::maxHalfWidth/30.,Z-Floor):
                                          MaxPeer?View.maxDockAt(X,Y*1.35,Z-Floor):
                                          View.unitAt(X,Offset[S]+Y*(View.solarbankMax()?1.2:1.),Z-Floor))-Aim;
            const double Lateral=FVector::DotProduct(Point,Side),Vertical=FVector::DotProduct(Point,Up);
            const double Fit=std::max(std::abs(Lateral)/(Lateral<0.?350.:289.),std::abs(Vertical)/267.);
            Distance=std::max(Distance,1477.*Fit+FVector::DotProduct(Point,Direction));
        }
        Eye=Aim+Direction*Distance;
    }
    else if(Stage==Phase::Delivery && Pad.pickup) PickupArrival(C,T,Eye,Aim);
    else if(Stage==Phase::Delivery)
    {
        FVector Moving,Camera;
        if(O.pallet())
        {
            const double Rear=solartruck::TruckY(T,Pad);
            const auto Track=solartruck::Route(solartruck::Phase(T),Rear,Pad);
            const double Gate=UpgradeEase(T,.19,.37),Follow=UpgradeEase(T,.31,.52);
            const double Roll=UpgradeEase(T,.65,.93);
            Moving=FMath::Lerp(FVector(Pad.TruckX,Rear+210.,166.),
                Track.Center+Track.Forward()*67.+FVector(0.,0.,solartruck::DeckHeight(T)*(1.-Roll)+91.),Gate);
            Camera=Moving+FVector(670.-760.*Roll,-1480.+790.*Gate,479.-149.*Follow);
        }
        else
        {
            // Hold a side view through the release. A rear view here would
            // hide the loops behind the crouching driver.
            const double Carry=std::min(1.,T/ParcelLanded);
            const double Slide=UpgradeEase(Carry,.16,.34),Walk=UpgradeEase(Carry,.43,.86);
            const double Lower=UpgradeEase(Carry,.91,1.);
            // Frame the space between the worker and the box so the helmet
            // and the near glove both clear the HUD as the driver stands.
            Moving=FMath::Lerp(UpgradeVanOrigin(Carry,Pad)+FVector(0.,52.,111.),
                UpgradeParcel(B,O,Carry,Pad)+FVector(12.-55.*Walk,0.,33.-20.*Walk+74.*Lower),Slide);
            Camera=Moving+FVector(649.-619.*Walk,-1090.+618.*Slide-20.*Walk,343.-166.*Slide+43.*Walk);
            // Cut when UpgradeVan first shows the driver, from the moving
            // wide shot to a stopped van and the hand on the sliding door.
            if(Carry>=.225 && Carry<.43)
            {
                const double DoorView=1.-UpgradeEase(Carry,.279,.43);
                const auto Door=UpgradeVanOrigin(Carry,Pad)+FVector(126.,-9.,91.);
                Moving=FMath::Lerp(Moving,Door,DoorView);
                Camera=FMath::Lerp(Camera,Door+FVector(153.,-490.,82.),DoorView);
            }
            // The driver walks back. Leave the delivered carton for the player.
            Aim=C+FVector(-4.,0.,.5*UpgradeBoxHeight(O));
            Eye=Aim+FVector(-156.,-218.,118.);
        }
        const double Cut=UpgradeEase(T,O.pallet()?.931:.885,1.);
        Eye=FMath::Lerp(Camera,Eye,Cut);
        Aim=FMath::Lerp(Moving,Aim,Cut);
    }
    else
    {
        const double Added=UpgradeAddedHeight(O)+(O.expansion()?UpgradeStack(B,O.station):0.);
        const double Spacing=UpgradeSpacing(B,O);
        const double Span=Spacing*(B.stationCount()+int(O.pair())-1);
        const double Rise=Stage==Phase::Unpack?UpgradeEase(T,.68,1.):1.;
        const double Close=Stage>=Phase::Reconnect?1.:0.;
        const double Y=UpgradeBayY*.5+Span*.49+8.;
        const double Distance=488.+Span*1.84+std::max(0.,Added-91.)*.93;
        const auto Zone=C+FVector(12.,Y,56.+Added*.15);
        Aim=FMath::Lerp(Aim,Zone,Rise);
        Eye=FMath::Lerp(Eye,Zone+FVector(-Distance,-Distance*.32,Distance*.43),Rise);
        // The socket on a tall stack is the join directly below its head.
        // Keep the loose plug visible from the front.
        const double LinkY=UpgradeBayY+(O.pair()?Spacing*.5:O.expansion()?12.:0.);
        const auto Detail=C+FVector(-12.,LinkY,(!O.pair() && !O.expansion()?80.:67.)+Added*.57);
        const double DetailD=316.+(O.pair()?72.:0.)+std::max(0.,Added-50.)*1.35;
        Aim=FMath::Lerp(Aim,Detail,Close);
        Eye=FMath::Lerp(Eye,Detail+FVector(-DetailD,DetailD*.49,DetailD*.48),Close);
        if(Stage==Phase::Reconnect && O.pair())
        {
            // Centre the active plug and its socket, one cable per action.
            Aim=ServicePort(G)+FVector(-12.,0.,-3.);
            Eye=Aim+FVector(-148.,-35.,79.);
        }
    }
    if(Pad.pickup && Stage>=Phase::Delivery && Stage<Phase::Done) PickupEye(C,Aim,Eye);
    if(!Pad.pickup && Stage==Phase::Delivery) solartruck::DeliverySight(B,Aim,Eye);
    Pivot=Aim; Look=(Aim-Eye).Rotation();
}
