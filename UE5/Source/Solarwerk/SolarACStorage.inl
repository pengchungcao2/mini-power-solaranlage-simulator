// The AC branch has no PV input. Its base and meter use a separate rack,
// and the same grid socket drives placement, reconnection and the lab model.
static double ACStoreHeight(int Id)
{
    return Id==0?48.9:Id==1?19.4+8.8:29.4;
}

static FVector ACStorePort(int Id)
{
    // STREAM is rear-fed. Both Zendure models are fed from the left.
    return Id==0?FVector(14.35+solar::acrack::streamShift,10.1,45.1):
           Id==1?FVector(-4.9,-20.5,23.62):FVector(7.18,-16.3,19.17);
}

void ACStoreUnit(int Id,FVector Base,FQuat Q,bool On)
{
    using namespace solarpaint;
    static_assert(solar::acStoreCount==3);
    const double H=ACStoreHeight(Id);
    const bool Eco=Id==0,Stack=Id==1;
    const double W=Eco?29.5:Stack?41.:32.6,D=Eco?28.7:Stack?32.:25.1;
    const double Half=W*.5,Front=-D*.5;
    constexpr int Smoked=0x141b24,ScreenOff=0x323d46;
    const int Signal=On?0x73ebc9:ScreenOff;
    // Reserve room behind the STREAM for the strain relief and cable bend.
    const double SeatX=Eco?solar::acrack::streamShift:0.;
    auto At=[&](double X,double Y,double Z){return Base+Q.RotateVector({X+SeatX,Y,Z});};
    auto Block=[&](double X,double Y,double Z,double Depth,double Width,double Height,int Tone){
        Part(At(X,Y,Z),{Depth,Width,Height},Tone,Q);
    };
    auto Shell=[&](double X,double Z,double Depth,double Width,double Height,double R,int Tone){
        Block(X,0.,Z,Depth,Width-2.*R,Height,Tone);
        Block(X,0.,Z,Depth-2.*R,Width,Height-.025,Tone);
        for(double A:{-1.,1.})for(double B:{-1.,1.}){
            const double U=X+A*(Depth*.5-R),V=B*(Width*.5-R);
            Beam(At(U,V,Z-Height*.5+.03),At(U,V,Z+Height*.5-.03),2.*R,Tone,true);
        }
    };
    for(double A:{-1.,1.})for(double B:{-1.,1.})
        Block(A*(D*.5-3.8),B*(Half-3.2),.28,3.8,3.6,.56,Rubber);
    if(Eco)
    {
        // STREAM AC 5000, 295 x 287 x 489 mm. The sloped console is
        // independent of the silver fascia. No solar glands on this unit.
        Shell(.17,(H+.5)*.5,D-4.1,W,H-.5,1.52,0x30363c);
        Shell(-.28,(H+.5)*.5,D-3.1,W-1.6,H-.94,1.27,0x535960);
        Block(Front+1.68,0.,21.18,3.37,W-1.,41.38,0xa7adb4);
        const auto ScreenQ=Q*FQuat(FVector::RightVector,.29);
        auto Screen=[&](double X,double Y,double Z){
            return At(Front+1.06,0.,45.31)+ScreenQ.RotateVector({X,Y,Z});
        };
        Part(Screen(1.38,0.,0.),{2.8,W-1.2,7.36},0x383e47,ScreenQ);
        DeviceLettering(At,"ECOFLOW",Front+.97,-7.8,45.31,1.48,.299,White);
        Part(Screen(-.09,6.6,0.),{.23,6.2,2.81},Smoked,ScreenQ);
        for(int I=-2;I<=2;++I)Part(Screen(-.25,6.6+I*.84,0.),{.12,.5,1.07},Signal,ScreenQ);
        Beam(Screen(0.,11.1,0.),Screen(-.24,11.1,0.),1.24,Signal,true);
        for(double A:{-1.,1.}){
            Block(.3,A*(Half-.1),45.2,11.,.4,3.3,Smoked);
            Block(.3,A*(Half+.12),46.12,10.94,.39,.66,0x676c72);
        }
        Block(11.9,0.,24.55,2.44,28.2,47.46,0x272d34);
        for(int I=-9;I<=9;++I)Block(13.71,1.41*I,21.82,1.27,.28,38.52,0x171b21);
        Block(13.47,10.1,45.1,1.41,5.04,5.53,Graphite);
        Block(11.3,Half-.2,35.6,4.7,.74,6.54,Smoked);
    }
    else
    {
        // The 2400 AC controller is 88 mm tall, on its own 194 mm AB3000X.
        // The AC+ is one enclosure, with no separate battery connection.
        const double Joint=Stack?19.4:22.31;
        const double HeadD=Stack?30.36:D,X=Front+HeadD*.5;
        Shell(0.,(Joint+.42)*.5,D,W,Joint-.62,1.44,Stack?0x8e939d:0xabb1ba);
        Shell(0.,Joint-.28,D+.05,W+.14,.7,.98,Smoked);
        Shell(X,(H+Joint)*.5,HeadD,W,H-Joint-.16,1.36,0xb0b5be);
        Shell(X,H-.19,HeadD+.16,W+.37,.38,1.36,0xc0c4ca);
        if(Stack)
        {
            for(double A:{-1.,1.}){
                Block(-2.,A*(Half+1.63),Joint-1.88,14.4,3.47,1.69,0x30b499);
                Block(-2.,A*(Half+3.33),Joint-1.78,10.4,.11,.44,Graphite);
            }
            Block(Front-.05,0.,Joint-5.3,.12,W-2.6,.34,Graphite);
            Block(Front-.06,0.,5.3,.12,W-2.6,.23,0xcbcfd2);
            DeviceLettering(At,"ZENDURE",Front-.13,0.,9.85,1.41,0.,0xe9ecec);
        }
        else
        {
            Block(Front-.08,0.,3.82,.19,W-2.72,.19,Iron);
            for(double A:{-1.,1.}){
                Block(-2.2,A*Half,25.9,11.94,.42,3.9,Graphite);
                Block(-2.2,A*(Half+.12),27.,11.84,.46,1.12,0xcdd1d6);
            }
            for(int I=-10;I<=10;++I)Block(D*.5+.4,I*1.36,13.2,.83,.29,23.4,0x65727c);
            Beam(At(7.18,-Half,7.17),At(7.18,-Half-1.11,7.17),2.25,Graphite,true);
        }
        const double Readout=(H+Joint)*.5,Panel=W*.097;
        for(double A:{-1.,1.}){
            Beam(At(Front,A*Panel,Readout),At(Front-.21,A*Panel,Readout),3.12,Smoked,true);
            Beam(At(Front-.16,A*Panel,Readout),At(Front-.32,A*Panel,Readout),.48,Signal,true);
            for(int K=0;K<5;++K)Block(X,(Half-1.63-K*.41)*A,H+.03,HeadD*.78,.13,.084,0x6a7281);
        }
        Block(Front-.13,0.,Readout,.27,2.*Panel,3.12,Smoked);
        for(int I=-2;I<=2;++I)Block(Front-.31,I*.54,Readout,.12,.32,1.05,Signal);
        Beam(At(Front,.33*W,Readout),At(Front-.36,.33*W,Readout),1.89,Iron,true);
        Beam(At(Front-.35,.33*W,Readout),At(Front-.48,.33*W,Readout),1.41,0xd5d9de,true);
        DeviceLettering(At,"ZENDURE",Front-.15,-.31*W,Readout,Stack?1.26:1.04,0.,0x424c5c);
        const auto Lid=Stack?At(4.3,-Half,23.62):At(7.18,-Half,13.67);
        Part(Lid,{5.87,1.21,5.56},Smoked,Q);
        Beam(Lid,Lid-Q.RotateVector({0.,1.33,0.}),4.87,Graphite,true);
    }
    const auto Port=Base+Q.RotateVector(ACStorePort(Id));
    const auto Out=Q.RotateVector(Eco?FVector::ForwardVector:-FVector::RightVector);
    Beam(Port-Out*.68,Port+Out*1.24,3.5,Graphite,true);
    Beam(Port+Out*1.21,Port+Out*1.48,2.46,Smoked,true);
}

// Negative progress omits an uninstalled item. The last pose for every
// service animation is also the pose used by the permanent equipment.
void ACStoreStand(int Id,FVector Foot,FQuat Q,bool Wall,bool On,double Isolate,double Meter,double Plug,bool Hands)
{
    using namespace solarpaint;
    auto At=[&](double X,double Y,double Z){return Foot+Q.RotateVector({X,Y,Z});};
    auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Tone){
        Part(At(X,Y,Z),{D,W,H},Tone,Q);
    };
    const auto F=Q.GetAxisX(),Side=Q.GetAxisY(),Up=Q.GetAxisZ();
    Block(0.,0.,solar::acrack::top-.85,2.*solar::acrack::halfDepth,2.*solar::acrack::halfShelf,1.7,Zinc);
    for(double A:{-1.,1.}){
        if(Wall){
            Block(solar::acrack::wallX-1.7,A*16.,27.,3.4,4.,53.,Iron);
            Beam(At(21.3,A*16.,1.56),At(-14.,A*16.,5.3),2.73,Zinc);
        }else{
            Block(.3,A*16.,.89,41.,5.2,1.78,Rubber);
            Block(.3,A*16.,3.54,41.,4.22,3.54,Iron);
        }
    }
    const double Sign=Id==0?1.:-1.,Y=Sign*solar::acrack::postY;
    Block(17.,Y,31.,4.,5.4,2.*(solar::acrack::postTop-31.),Zinc);
    Block(17.,Sign*28.,4.4,3.8,18.,2.6,Iron);
    Block(12.9,Y,31.,7.,10.8,15.2,White);
    Block(9.26,Y,31.,.6,6.8,10.5,Graphite);
    const auto Lever=At(7.84,Y,34.-6.*Isolate);
    Part(Lever,{3.,5.2,3.8},Isolate>.5?Gold:Mint,Q);
    if(Hands && Meter<0.) ReplacementGlove(Lever-F*3.,F,Up,1);
    if(Meter>=0.){
        const auto Gauge=At(10.47-29.*(1.-Meter),Y,52.+9.*(1.-Meter));
        Part(Gauge,{9.3,12.5,11.1},White,Q);
        Part(Gauge-F*4.85+Up,{.51,9.,4.6},Graphite,Q);
        Part(Gauge-F*5.19+Up,{.22,7.8,3.4},On?Mint:0x91a99c,Q);
        for(double K:{-1.,1.})Part(Gauge-F*4.76-Up*3.+Side*(K*2.),{.65,2.1,1.24},Iron,Q);
        if(Hands && Plug<0.)ReplacementGlove(Gauge-F*5.6,F,Up,1);
    }
    if(Plug<0.)return;
    const auto Axis=Id==0?F:-Side;
    const auto Port=Foot+Up*solar::acrack::top+Q.RotateVector(ACStorePort(Id));
    const auto Tip=Port+Axis*(1.46+2.6*(1.-Plug))+Up*(1.45*(1.-Plug));
    const auto Exit=Tip+Axis*4.;
    Beam(Tip,Exit,3.1,Graphite,true);
    Beam(Tip+Axis*.4,Tip+Axis*1.14,3.28,Plug>.99?Mint:Gold,true);
    Beam(Tip-Axis*1.4,Tip,2.38,Iron,true);
    // The rear-fed bend stays in front of the vertical wall rail. Both
    // service loops enter the isolator from below through a separate gland.
    const auto End=At(12.9,Y,21.8);
    Beam(End-Up*.22,End+Up*1.68,2.1,Iron,true);
    const auto Turn=Id==0?At(13.5,Y-8.,16.):At(-1.,Y+4.,13.);
    UpgradeLead(Exit,Exit+Axis*(Id==0?1.:3.),Turn-Side*(Sign*5.)-Up*1.5,Turn,1.12,Graphite);
    UpgradeLead(Turn,Turn+Side*(Sign*4.)+Up*1.2,End-Up*9.,End,1.12,Graphite);
    // Reach down from the open top of the rear gap instead of putting the
    // operator's forearm behind the masonry. Side plugs stay front-accessible.
    if(Hands){
        if(Id==0) ReplacementGlove(Exit+Up*1.1,(Side+F*.12-Up*.65).GetSafeNormal(),Up,1);
        else ReplacementGlove(Exit-Side*1.3-F*1.7,(Side+F*.28).GetSafeNormal(),Up,1);
    }
}

void ACStoreInstalled(const solar::Build& B,bool On)
{
    const auto Face=B.unitAnchor().face;
    const auto Q=solarpaint::Tilt(B.inclination(Face));
    const auto Foot=solarpaint::P(B.unitAt(0.,B.acStoreOffset,0.));
    ACStoreUnit(B.acStore,Foot+Q.GetAxisZ()*solar::acrack::top,Q,On);
    ACStoreStand(B.acStore,Foot,Q,Face==solar::Face::Facade,On,0.,1.,1.,false);
}

// Show indoor work on the same inspection pad as the existing microinverter.
// Outdoor and wall installations use the actual checked location.
static void ACStoreWorkSite(solar::Build& B)
{
    if(!solar::Build::indoor(B.unitAnchor().face))return;
    const auto Center=UpgradeGround(B,false);
    B.mount={solar::Face::Ground,Center.X,Center.Y};
}

bool ACStoreUpgrade(const ASolarPawn& Pawn)
{
    using Stage=solar::UpgradePhase;
    using namespace solarpaint;
    const auto& G=Pawn.Session;
    const auto& O=G.upgrade.offer;
    const auto S=G.upgrade.phase;
    if(!O.addAC() || S<Stage::Unpack || S>=Stage::Done)return false;
    const double T=Pawn.UpgradeT;
    const auto& B=G.cfg;
    if(S==Stage::Unpack){
        const auto Pad=solartruck::UpgradeLanding(B,O);
        const auto Ground=UpgradeGround(B,Pad);
        PickupBay(Pad,Ground);
        if(O.pallet())UpgradeSkid(Ground,FQuat(FVector::UpVector,.5*UE_PI));
        const auto Box=Ground+FVector(0.,0.,O.pallet()?12.:0.);
        UpgradeCarton(Box,FQuat::Identity,O,T);
        ACStoreUnit(O.acStore,Box+FVector(0.,0.,2.6),FQuat::Identity,false);
        const double Reach=UpgradeEase(T,.01,.17)*(1.-UpgradeEase(T,.8,1.));
        if(Reach>.001)for(int Hand:{-1,1}){
            const double H=UpgradeBoxHeight(O,T),Fold=UpgradeEase(T,.48,.96)*UE_PI*.5;
            const auto Touch=Box+FVector(-19.-(H-1.)*std::sin(Fold),Hand*18.,(H-1.)*std::cos(Fold)+6.);
            ReplacementGlove(Touch+FVector(-23.,0.,21.)*(1.-Reach),FVector::ForwardVector,FVector::UpVector,Hand);
        }
        return true;
    }
    auto Work=B;
    ACStoreWorkSite(Work);
    if(solar::Build::indoor(B.unitAnchor().face)) DeviceBody(Work,&G,true,nullptr);
    const auto Face=Work.unitAnchor().face;
    const auto Q=Tilt(Work.inclination(Face));
    const auto Foot=P(Work.unitAt(0.,O.acStoreOffset,0.));
    const auto Up=Q.GetAxisZ(),F=Q.GetAxisX(),Side=Q.GetAxisY();
    const double Move=UpgradeEase(T,.06,.88);
    const bool Mount=S==Stage::Place && !Pawn.UpgradeTask;
    const double Meter=S>Stage::Place?1.:S==Stage::Place && !Mount?Move:-1.;
    const double Plug=S>Stage::Reconnect?1.:S==Stage::Reconnect?Move:-1.;
    const bool Hands=T>.025 && T<.91 && S!=Stage::Test;
    ACStoreStand(O.acStore,Foot,Q,Face==solar::Face::Facade,false,S==Stage::Isolate?Move:1.,Meter,Plug,Hands && !Mount);
    if(S>=Stage::Place){
        const double Travel=Mount?1.-Move:0.;
        const auto Base=Foot+Up*(solar::acrack::top+8.*Travel+18.*std::sin(Travel*UE_PI))-F*(38.*Travel);
        ACStoreUnit(O.acStore,Base,Q,false);
        if(Mount && Hands)for(int Hand:{-1,1}){
            const double GripY=O.acStore==0?16.:O.acStore==1?23.5:17.3;
            const double GripZ=O.acStore==1?17.6:ACStoreHeight(O.acStore)-3.4;
            const double GripX=O.acStore==0?solar::acrack::streamShift-3.:-3.;
            ReplacementGlove(Base+Side*(GripY*Hand)+Up*GripZ+F*GripX,F,Up,Hand);
        }
    }
    return true;
}

static bool ACStoreCamera(const ASolarPawn& Pawn,FVector& Eye,FRotator& Look,FVector& Aim)
{
    using Stage=solar::UpgradePhase;
    const auto& G=Pawn.Session;
    const auto& O=G.upgrade.offer;
    const auto S=G.upgrade.phase;
    if(!O.addAC() || S<Stage::Unpack || S>=Stage::Done)return false;
    if(S==Stage::Unpack){
        const auto Pad=solartruck::UpgradeLanding(G.cfg,O);
        const auto Center=UpgradeGround(G.cfg,Pad);
        Aim=Center+FVector(0.,0.,(O.pallet()?12.:0.)+.47*UpgradeBoxHeight(O));
        Eye=Aim+FVector(-178.,-97.,111.);
        if(Pad.pickup)PickupEye(Center,Aim,Eye);
    }else{
        auto View=G.cfg;
        ACStoreWorkSite(View);
        const auto Face=View.unitAnchor().face;
        const auto Q=solarpaint::Tilt(View.inclination(Face));
        const auto Base=solarpaint::P(View.unitAt(0.,O.acStoreOffset,0.));
        const bool Mount=S==Stage::Place && !Pawn.UpgradeTask;
        const bool Wire=S==Stage::Reconnect;
        const double Sign=O.acStore? -1.:1.;
        const double H=ACStoreHeight(O.acStore);
        const double Rise=Face==solar::Face::Terrace?162.:Mount?81.:48.;
        const FVector Target=Mount?FVector(-11.,0.,H*.5+16.):Wire?
            ACStorePort(O.acStore)+FVector(0.,Sign*4.,6.):FVector(7.,Sign*31.,S==Stage::Place?51.:35.);
        Aim=Base+Q.RotateVector(Target);
        Eye=Aim+Q.RotateVector(Mount?FVector(-177.,Sign*94.,Rise):Wire?
            FVector(O.acStore?-48.:8.,Sign*117.,Rise):FVector(-125.,Sign*47.,Rise));
    }
    Look=(Aim-Eye).Rotation();
    return true;
}
