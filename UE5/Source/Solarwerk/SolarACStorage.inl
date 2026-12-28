// The AC branch has no PV input. Its base and meter use a separate rack,
// and the same grid socket drives placement, reconnection and the lab model.
static double ACStoreHeight(int Id,int Packs=0)
{
    if(Id==solar::solarbankMaxAC) return SolarMaxHeight(true,Packs);
    return Id==0?48.9:Id==1?19.4+8.8:29.4;
}

static FVector ACStorePort(int Id,int Packs=0)
{
    if(Id==solar::solarbankMaxAC) return SolarMaxACPort(true,Packs);
    // STREAM is rear-fed. Both Zendure models are fed from the left.
    return Id==0?FVector(14.35+solar::acrack::streamShift,10.1,45.1):
           Id==1?FVector(-4.9,-20.5,23.62):FVector(7.18,-16.3,19.17);
}

void ACStoreUnit(int Id,FVector Base,FQuat Q,bool On,int Packs=0)
{
    using namespace solarpaint;
    static_assert(solar::acStoreCount==4);
    if(Id==solar::solarbankMaxAC) { SolarMaxUnit(Base,Q,true,On,Packs); return; }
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
        for(int I=-9;I<=9;++I){
            Block(13.71,1.41*I,16.5,1.27,.28,22.4,0x171b21);
            Block(13.71,1.41*I,34.4,1.27,.28,11.9,0x171b21);
            if(I<5)Block(13.71,1.41*I,44.2,1.27,.28,7.6,0x171b21);
        }
        Block(13.47,10.1,45.1,1.41,5.04,5.53,Graphite);
        Block(13.1,-11.1,2.1,2.5,5.7,3.2,Graphite);
        // PE screw, hinged side cover, catch and lower louvers.
        Block(9.65,Half-.08,31.8,7.7,.34,20.2,Smoked);
        Block(9.65,Half+.14,31.5,6.9,.33,15.4,Graphite);
        Beam(At(6.7,Half+.26,38.9),At(12.6,Half+.26,38.9),.61,Smoked,true);
        Block(9.65,Half+.36,24.3,2.6,.19,.6,Smoked);
        Beam(At(9.65,Half-.01,40.3),At(9.65,Half+.44,40.3),.89,Iron,true);
        for(int I=0;I<5;I++)Block(9.65,Half+.04,10.4+I*1.8,5.9,.25,.6,Graphite);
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
                for(double End:{-1.,1.})Block(-2.+6.2*End,A*(Half+1.63),Joint-1.88,2.,3.47,1.69,0x30b499);
                Block(-2.,A*(Half+2.97),Joint-1.88,14.4,.81,1.69,0x30b499);
                Block(-2.,A*(Half+3.33),Joint-1.78,10.4,.11,.44,Graphite);
            }
            Block(Front-.05,0.,Joint-5.3,.12,W-2.6,.34,Graphite);
            Block(Front-.06,0.,5.3,.12,W-2.6,.23,0xcbcfd2);
            DeviceLettering(At,"ZENDURE",Front-.13,0.,9.85,1.41,0.,0xe9ecec);
            for(int I=-16;I<=16;++I)Block(X,I*1.14,H+.03,HeadD-1.7,.17,.078,0x8e949a);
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
            Beam(At(7.18,-Half-1.08,7.17),At(7.18,-Half-1.23,7.17),1.61,Iron,true);
            // 2400 AC+ §6.2 items 5, 6, 7 and 9. RJ45 for Smart CT on
            // the right side, separate from the left-hand grid lead.
            Beam(At(7.18,Half-.1,10.51),At(7.18,Half+.78,10.51),2.54,Graphite,true);
            Block(7.18,Half+.79,10.51,1.41,.16,1.11,Iron);
            Block(7.18,Half+.88,10.51,1.15,.12,.87,Smoked);
            Block(7.18,Half+.89,9.96,.56,.11,.33,Smoked);
            Beam(At(7.73,-11.44,H-.51),At(7.73,-11.44,H+1.89),.94,Graphite,true);
            Block(0.,11.3,.44,5.1,5.3,.36,Graphite);
            Beam(At(0.,11.3,.47),At(0.,11.3,.12),3.7,Smoked,true);
            for(double A:{-1.,1.}){
                for(int I=0;I<20;I++)Block(10.49,A*Half,2.15+I*1.34,3.75,.41,.38,0x65727c);
                Block(10.1,A*Half,3.6,4.5,.51,1.9,Iron);
                Block(12.4,A*(Half+.34),3.6,.4,1.21,1.9,Iron);
            }
        }
        const double Readout=(H+Joint)*.5,Panel=W*.097;
        for(double A:{-1.,1.}){
            Beam(At(Front,A*Panel,Readout),At(Front-.21,A*Panel,Readout),3.12,Smoked,true);
            Beam(At(Front-.16,A*Panel,Readout),At(Front-.32,A*Panel,Readout),.48,Signal,true);
            if(!Stack)for(int K=0;K<5;++K)Block(X,(Half-1.63-K*.41)*A,H+.03,HeadD*.78,.13,.084,0x6a7281);
        }
        Block(Front-.13,0.,Readout,.27,2.*Panel,3.12,Smoked);
        for(int I=-2;I<=2;++I)Block(Front-.31,I*.54,Readout,.12,.32,1.05,Signal);
        Beam(At(Front,.33*W,Readout),At(Front-.36,.33*W,Readout),1.89,Iron,true);
        Beam(At(Front-.35,.33*W,Readout),At(Front-.48,.33*W,Readout),1.41,0xd5d9de,true);
        DeviceLettering(At,"ZENDURE",Front-.15,-.31*W,Readout,Stack?1.26:1.04,0.,0x424c5c);
        const auto Lid=Stack?At(4.3,-Half,23.62):At(7.18,-Half,13.67);
        Part(Lid,{5.87,1.21,5.56},Smoked,Q);
        Beam(Lid,Lid-Q.RotateVector({0.,1.33,0.}),4.87,Graphite,true);
        Part(Lid+Q.RotateVector({0.,-1.32,2.37}),{4.21,.69,.66},Smoked,Q);
    }
    const auto Port=Base+Q.RotateVector(ACStorePort(Id));
    const auto Out=Q.RotateVector(Eco?FVector::ForwardVector:-FVector::RightVector);
    Beam(Port-Out*.68,Port+Out*1.24,3.5,Graphite,true);
    Beam(Port+Out*1.21,Port+Out*1.48,2.46,Smoked,true);
}

// Negative progress omits an uninstalled item. The last pose for every
// service animation is also the pose used by the permanent equipment.
void ACStoreStand(int Id,FVector Foot,FQuat Q,bool Wall,double Isolate,double Plug,bool Hands,int Packs,double Slope,
                  double Park=0.,bool LeverTask=false)
{
    using namespace solarpaint;
    auto At=[&](double X,double Y,double Z){return Foot+Q.RotateVector({X,Y,Z});};
    auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Tone){
        Part(At(X,Y,Z),{D,W,H},Tone,Q);
    };
    const auto F=Q.GetAxisX(),Side=Q.GetAxisY(),Up=Q.GetAxisZ();
    const bool MaxAC=Id==solar::solarbankMaxAC;
    Block(0.,0.,solar::acrack::top-.85,2.*solar::acrack::halfDepth,MaxAC?72.:2.*solar::acrack::halfShelf,1.7,Zinc);
    for(double A:{-1.,1.}){
        if(Wall && !MaxAC){
            Block(solar::acrack::wallX-1.7,A*16.,27.,3.4,4.,53.,Iron);
            Beam(At(21.3,A*16.,1.56),At(-14.,A*16.,5.3),2.73,Zinc);
        }else{
            if(MaxAC && Slope!=0.){
                // The four bearing pads follow the roof. Their legs end
                // on the same horizontal runner on either side of the ridge.
                const auto PadQ=Tilt(Slope);
                for(double X:{-solar::acrack::legX,solar::acrack::legX}){
                    const auto Pad=At(X,A*solar::acrack::legY,-solar::maxbank::clearance(Slope,X));
                    const auto Pin=Pad+PadQ.GetAxisZ()*.8;
                    Part(Pin,{6.4,6.6,1.6},Rubber,PadQ);
                    Beam(Pin,At(X,A*solar::acrack::legY,2.08),2.93,Zinc,true);
                    Beam(Pin,At(0.,A*solar::acrack::legY,1.95),1.46,Iron);
                }
            }else{
                const double Gap=MaxAC?solar::maxbank::clearance(0.,0.):0.;
                Block(.3,A*16.,(1.78-Gap)*.5,41.,5.2,1.78+Gap,Rubber);
            }
            Block(.3,A*16.,3.54,41.,4.22,3.54,Iron);
        }
    }
    // The outdoor post carries only the AC isolator. Keep the A17E2 side port clear.
    const double Sign=Id==0 || MaxAC?1.:-1.,Y=MaxAC?solar::acrack::maxPostY:Sign*solar::acrack::postY;
    const double Shift=MaxAC?-17.:0.;
    Block(17.+Shift,Y,21.,4.,5.4,41.,Zinc);
    Block(17.+Shift,MaxAC?34.:Sign*28.,4.4,3.8,18.,2.6,Iron);
    Block(12.9+Shift,Y,31.,7.,10.8,15.2,White);
    Block(9.26+Shift,Y,31.,.6,6.8,10.5,Graphite);
    const auto Lever=At(7.84+Shift,Y,34.-6.*Isolate);
    Part(Lever,{3.,5.2,3.8},Isolate>.5?Gold:Mint,Q);
    if(Hands && (Plug<0. || LeverTask))
        ReplacementGlove(Lever-F*3.,F,Up,1,-F*16.+Side*7.-Up*28.);
    if(Plug<0.)return;
    const auto Axis=Id==0?F:MaxAC?Side:-Side;
    const auto Port=Foot+Up*solar::acrack::top+Q.RotateVector(ACStorePort(Id,Packs));
    // Disconnect before lifting. The service lead rests behind the switch
    // while the stack moves, independent of the number of incoming packs.
    const auto Loose=Port+Axis*(1.46+2.6*(1.-Plug))+Up*(1.45*(1.-Plug));
    const auto Tip=FMath::Lerp(Loose,At(9.6,Y,27.),Park);
    const auto Exit=Tip+Axis*4.;
    Beam(Tip,Exit,3.1,Graphite,true);
    Beam(Tip+Axis*.4,Tip+Axis*1.14,3.28,Plug>.99?Mint:Gold,true);
    Beam(Tip-Axis*1.4,Tip,2.38,Iron,true);
    // The rear-fed bend stays in front of the vertical wall rail. Both
    // service loops enter the isolator from below through a separate gland.
    const auto End=At(12.9+Shift,Y,21.8);
    Beam(End-Up*.22,End+Up*1.68,2.1,Iron,true);
    const auto Turn=MaxAC?At(7.,Y,14.):Id==0?At(13.5,Y-8.,16.):At(-1.,Y+4.,13.);
    UpgradeLead(Exit,Exit+Axis*(Id==0?1.:3.),Turn-Side*(Sign*5.)-Up*1.5,Turn,1.12,Graphite);
    UpgradeLead(Turn,Turn+Side*(Sign*4.)+Up*1.2,End-Up*9.,End,1.12,Graphite);
    // Reach down from the open top of the rear gap instead of putting the
    // operator's forearm behind the masonry. Side plugs stay front-accessible.
    if(Hands && !LeverTask){
        if(Id==0) ReplacementGlove(Exit+Up*1.1,(Side+F*.12-Up*.65).GetSafeNormal(),Up,1);
        else if(MaxAC){
            // Grasp the strain relief behind the barrel. Keep the socket
            // and its indicator in view throughout the mating stroke.
            ReplacementGlove(Exit+Side*4.6-F*1.4-Up*1.2,(-Side+F*.17-Up*.14).GetSafeNormal(),
                             Up,-1,Side*26.-F*18.+Up*3.,3.);
        }
        else ReplacementGlove(Exit-Side*1.3-F*1.7,(Side+F*.28).GetSafeNormal(),Up,1);
    }
}

// A17E2 quick guide §5. The same angle brackets as on the AE111
// fasten to the back of the stand in freestanding game scenes. A facade
// installation bridges the remaining gap to the masonry at every pair.
void ACStoreSupport(FVector Foot,FQuat Q,bool Wall,int Packs,bool Fixed)
{
    using namespace solarpaint;
    const auto Seat=Foot+Q.GetAxisZ()*solar::acrack::top;
    SolarMaxSupport(Seat,Q,true,Packs,Wall,0.,Fixed);
    if(!Wall) return;
    constexpr double Back=solar::maxbank::postBack,WallX=solar::acrack::floorX;
    for(int Row=0;Row<solar::maxbank::supportRows(Packs);++Row){
        const int Layer=solar::maxbank::supportLayer(Packs,Row);
        const double Z=solar::maxbank::postHeight(Layer)-3.4;
        for(double Sign:{-1.,1.}){
            const double Y=Sign*solar::maxbank::postY;
            auto At=[&](double X,double Offset){return Seat+Q.RotateVector({X,Y+Offset,Z});};
            Part(At((Back+WallX)*.5,0.),{WallX-Back,3.2,3.2},Iron,Q);
            Part(At(WallX-.22,0.),{.44,6.4,5.8},Zinc,Q);
            for(double Bolt:{-2.37,2.37})
                Beam(At(WallX-.94,Bolt),At(WallX-.38,Bolt),.86,Iron,true);
        }
    }
}

void ACStoreInstalled(const solar::Build& B,bool On)
{
    const auto Face=B.unitAnchor().face;
    const double Slope=B.inclination(Face);
    const bool Wall=Face==solar::Face::Facade;
    const auto Q=B.solarbankMaxACStore()?FQuat::Identity:solarpaint::Tilt(Slope);
    const auto Foot=solarpaint::P(B.acAt(0.,0.,0.));
    ACStoreUnit(B.acStore,Foot+Q.GetAxisZ()*solar::acrack::top,Q,On,B.packs);
    ACStoreStand(B.acStore,Foot,Q,Wall,0.,1.,false,B.packs,Slope);
    if(B.solarbankMaxACStore()) ACStoreSupport(Foot,Q,Wall,B.packs,true);
}

// Show indoor work on the same inspection pad as the existing microinverter.
// Outdoor and wall installations use the actual checked location.
static void ACStoreWorkSite(solar::Build& B)
{
    if(!solar::Build::indoor(B.unitAnchor().face))return;
    const auto Center=UpgradeGround(B,false);
    B.mount={solar::Face::Ground,Center.X,Center.Y};
}

// AE1X0 instruments are indoor-only. Show the electrician's work on the
// indoor service panel in an isolated cabinet cutaway, clear of the roof.
static bool ACStoreMeterTask(const ASolarPawn& Pawn)
{
    const auto& U=Pawn.Session.upgrade;
    return U.offer.addAC() && U.phase==solar::UpgradePhase::Place && Pawn.UpgradeTask==1;
}
static FVector ACStoreMeterCenter(){return FVector(0.,0.,5000.);}
void ACStoreMeterCabinet(solar::meterchoice::Id Model,double T)
{
    using namespace solarpaint;
    const auto Back=ACStoreMeterCenter();
    const auto Q=FQuat::Identity;
    const auto At=[&](double X,double Y,double Z){return Back+FVector(X,Y,Z);};
    Part(At(6.,0.,0.),{6.,480.,320.},0xd8d7ce,Q);
    Part(At(1.5,0.,0.),{3.,50.,58.},0x96a1a8,Q);
    for(double K:{-1.,1.}){
        Part(At(-1.6,K*24.,0.),{3.2,2.,58.},White,Q);
        Part(At(-1.6,0.,K*28.),{3.2,46.,2.},White,Q);
        Part(At(-1.2,0.,K*17.4),{2.4,45.4,18.3},0xe3e6e9,Q);
        Part(At(-2.56,18.,K*17.4),{.32,2.2,3.4},Graphite,Q);
        Part(At(-2.92,18.,K*17.4),{.42,1.2,2.2},Zinc,Q);
    }
    const double Travel=1.-UpgradeEase(T,.15,.82);
    ServiceMeterPanel(Back,Q,Model,false,Travel);
    const double Reach=UpgradeEase(T,.01,.15)*(1.-UpgradeEase(T,.82,.97));
    if(Reach>.001){
        // Keep the front indicators visible as the electrician lifts the
        // instrument onto the rail and withdraws from its left shoulder.
        using M=solar::meterchoice::Id;
        const double Edge=Model==M::Solix || Model==M::Eco || Model==M::ZenCT?5.7:4.86;
        const auto Grip=At(-8.85,-Edge,0.)+MeterOffset(Q,Model,Travel,29.)-FVector(30.,14.,27.)*(1.-Reach);
        ReplacementGlove(Grip,FVector::ForwardVector,FVector::UpVector,-1,FVector(-18.,-8.,-25.));
    }
}

// Temporary lifting tackle in the installation animation only. The lower
// carrier enters from the front so it never passes through the raised head.
void ACStoreLift(FVector Base,FQuat Q,double Height,bool LowerCarrier=false)
{
    using namespace solarpaint;
    auto At=[&](double X,double Y,double Z){return Base+Q.RotateVector({X,Y,Z});};
    constexpr int Paint=0xe6a026;
    constexpr double Jaw=34.78;
    const double Grip=Height-12.,Bar=Height+9.;
    for(double K:{-1.,1.})
    {
        const double Y=Jaw*K;
        Part(At(-6.,K*33.8,Grip),{8.,.6,7.},Rubber,Q);
        Part(At(-6.,Y,Grip),{7.,1.36,6.},Paint,Q);
        if(LowerCarrier)
        {
            Part(At(-16.,Y,Grip),{15.,1.28,3.2},Iron,Q);
            Part(At(-23.5,Y,Grip),{3.,2.2,4.2},Paint,Q);
            Beam(At(-23.5,Y,Grip+2.),At(-23.5,Y,Grip+260.),.65,Graphite,true);
        }
        else
        {
            Part(At(-6.,Y,(Bar+Grip)*.5),{3.3,1.3,Bar-Grip},Iron,Q);
            Beam(At(-6.,Y,Bar),At(-6.,K*2.,Bar+15.),.8,Graphite,true);
        }
        Beam(At(-6.,Y,Grip),At(-6.,K*35.68,Grip),1.85,Zinc,true);
    }
    if(!LowerCarrier)
    {
        Part(At(-6.,0.,Bar),{3.6,71.,2.9},Paint,Q);
        Part(At(-6.,0.,Bar+15.),{3.,5.,4.},Iron,Q);
        Beam(At(-6.,0.,Bar+17.),At(-6.,0.,Bar+260.),.85,Graphite,true);
    }
}

bool ACStoreUpgrade(const ASolarPawn& Pawn)
{
    using Stage=solar::UpgradePhase;
    using namespace solarpaint;
    const auto& G=Pawn.Session;
    const auto& O=G.upgrade.offer;
    const auto S=G.upgrade.phase;
    if((!O.addAC() && !O.extendAC()) || S<Stage::Unpack || S>=Stage::Done)return false;
    const double T=Pawn.UpgradeT;
    const auto& B=G.cfg;
    if(ACStoreMeterTask(Pawn)){
        ACStoreMeterCabinet(O.proposedMeter(),T);
        return true;
    }
    if(S==Stage::Unpack){
        const auto Pad=solartruck::UpgradeLanding(B,O);
        const auto Ground=UpgradeGround(B,Pad);
        PickupBay(Pad,Ground);
        if(O.pallet())UpgradeSkid(Ground,FQuat(FVector::UpVector,.5*UE_PI));
        const auto Box=Ground+FVector(0.,0.,O.pallet()?12.:0.);
        UpgradeCarton(Box,FQuat::Identity,O,T);
        const auto Bottom=Box+FVector(0.,0.,2.6);
        if(O.extendAC()) UpgradeIncoming(O,Bottom,false);
        else ACStoreUnit(O.acStore,Bottom,FQuat::Identity,false,O.newPacks());
        const double Reach=UpgradeEase(T,.01,.17)*(1.-UpgradeEase(T,.8,1.));
        if(Reach>.001)for(int Hand:{-1,1}){
            const double H=UpgradeBoxHeight(O,T),Fold=UpgradeEase(T,.48,.96)*UE_PI*.5;
            const auto Touch=Box+FVector(-19.-(H-1.)*std::sin(Fold),Hand*18.,(H-1.)*std::cos(Fold)+6.);
            ReplacementGlove(Touch+FVector(-23.,0.,21.)*(1.-Reach),FVector::ForwardVector,FVector::UpVector,Hand,
                             FVector(-19.,Hand*7.,-30.));
        }
        return true;
    }
    auto Work=B;
    ACStoreWorkSite(Work);
    if(solar::Build::indoor(B.unitAnchor().face)) DeviceBody(Work,&G,true,nullptr);
    Work.acStore=O.acStore;
    Work.acStoreOffset=O.acStoreOffset;
    const auto Face=Work.unitAnchor().face;
    const bool Wall=Face==solar::Face::Facade;
    const double Slope=Work.inclination(Face);
    const auto Q=Work.solarbankMaxACStore()?FQuat::Identity:Tilt(Slope);
    const auto Foot=P(Work.acAt(0.,0.,0.));
    const auto Up=Q.GetAxisZ(),F=Q.GetAxisX(),Side=Q.GetAxisY();
    const double Move=UpgradeEase(T,.06,.88);
    const bool Mount=S==Stage::Place && !Pawn.UpgradeTask;
    const bool Extend=O.extendAC(),Disconnect=Extend && S==Stage::Isolate;
    const bool ReturnCable=Extend && S==Stage::Reconnect;
    const bool AtLever=Disconnect && T<.45;
    const double Plug=Disconnect?1.-UpgradeEase(T,.50,.70):ReturnCable?UpgradeEase(T,.31,.88):
        Extend && S==Stage::Place?0.:S>Stage::Reconnect?1.:S==Stage::Reconnect?Move:-1.;
    const double Park=Disconnect?UpgradeEase(T,.70,.94):ReturnCable?1.-UpgradeEase(T,.02,.31):
        Extend && S==Stage::Place?1.:0.;
    const bool Hands=T>.025 && T<.91 && S!=Stage::Test && !(Disconnect && T>.40 && T<.49);
    const int Packs=B.packs+O.newPacks();
    ACStoreStand(O.acStore,Foot,Q,Wall,Disconnect?UpgradeEase(T,.06,.39):S==Stage::Isolate?Move:1.,Plug,
        Hands && (S==Stage::Isolate || S==Stage::Reconnect),Disconnect?B.packs:Packs,Slope,Park,AtLever);
    if(O.extendAC() && S<=Stage::Place)
    {
        // Lift the existing tower and slide the add-ons under it. The
        // original microinverters remain on their own brackets throughout.
        const FUpgradeLiftPose Lift(S==Stage::Place?T:0.);
        const auto Seat=Foot+Up*solar::acrack::top;
        ACStoreSupport(Foot,Q,Wall,Lift.Take>0.?Packs:B.packs,Lift.Take==0. || Lift.Lock>=1.);
        const auto Raised=Seat+Up*Lift.HeadRise(UpgradeAddedHeight(O));
        SolarMaxUnit(Raised,Q,true,false,B.packs);
        if(S==Stage::Place)
        {
            const auto Added=Seat+F*(solar::maxbank::packOffset(true)-54.*(1.-Lift.Traverse))+Up*(5.*(1.-Lift.Lower));
            if(Lift.Lock<1.)ACStoreLift(Raised,Q,SolarMaxHeight(true,B.packs));
            if(Lift.Lower<1.)ACStoreLift(Added,Q,O.newPacks()*solar::maxbank::pitch,true);
            for(int I=0;I<O.newPacks();++I)
                SolarMaxPack(Added+Up*(I*solar::maxbank::pitch),Q,false,I+1==O.newPacks() && Lift.Lock<.7);
        }
        return true;
    }
    if(Work.solarbankMaxACStore())
        ACStoreSupport(Foot,Q,Wall,Packs,S>=Stage::Place && (!Mount || Move>=1.));
    if(S>=Stage::Place){
        const double Travel=Mount?1.-Move:0.;
        const auto Base=Foot+Up*(solar::acrack::top+8.*Travel+18.*std::sin(Travel*UE_PI))-F*(38.*Travel);
        ACStoreUnit(O.acStore,Base,Q,false,Packs);
        if(Mount && Work.solarbankMaxACStore()){
            if(Move<1.)ACStoreLift(Base,Q,SolarMaxHeight(true,Packs));
        }
        else if(Mount && Hands)for(int Hand:{-1,1}){
            const double GripY=O.acStore==solar::solarbankMaxAC?34.4:O.acStore==0?16.:O.acStore==1?23.5:17.3;
            const double GripZ=O.acStore==1?17.6:ACStoreHeight(O.acStore,Packs)-3.4;
            const double GripX=O.acStore==0?solar::acrack::streamShift-3.:-3.;
            ReplacementGlove(Base+Side*(GripY*Hand)+Up*GripZ+F*GripX,F,Up,Hand,-F*24.+Side*(Hand*8.)-Up*22.);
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
    if((!O.addAC() && !O.extendAC()) || S<Stage::Unpack || S>=Stage::Done)return false;
    if(ACStoreMeterTask(Pawn)){
        Aim=ACStoreMeterCenter()+FVector(-8.,0.,1.);
        Eye=Aim+FVector(-123.,21.,12.);
    }else if(S==Stage::Unpack){
        const auto Pad=solartruck::UpgradeLanding(G.cfg,O);
        const auto Center=UpgradeGround(G.cfg,Pad);
        Aim=Center+FVector(0.,0.,(O.pallet()?12.:0.)+.47*UpgradeBoxHeight(O));
        // The single expansion pack ships in a shallower carton. Frame
        // the flap and wrists without revealing the end of the sleeves.
        const double CartonScale=O.extendAC() && O.newPacks()==1 ? .87 : std::max(1.,UpgradeBoxHeight(O)/100.);
        Eye=Aim+FVector(-178.,-97.,111.)*CartonScale;
        if(Pad.pickup)PickupEye(Center,Aim,Eye);
    }else{
        auto View=G.cfg;
        ACStoreWorkSite(View);
        View.acStore=O.acStore;
        View.acStoreOffset=O.acStoreOffset;
        const auto Face=View.acStoreAnchor().face;
        const auto Q=View.solarbankMaxACStore()?FQuat::Identity:solarpaint::Tilt(View.inclination(Face));
        const auto Base=solarpaint::P(View.acAt(0.,0.,0.));
        const bool Mount=S==Stage::Place && !Pawn.UpgradeTask;
        const bool Wire=S==Stage::Reconnect;
        const bool MaxAC=O.acStore==solar::solarbankMaxAC;
        const int Packs=View.packs+O.newPacks();
        const double Sign=O.acStore && !MaxAC?-1.:1.;
        const double H=ACStoreHeight(O.acStore,Packs);
        const double Rise=Face==solar::Face::Terrace?162.:Mount?81.:48.;
        const FVector Target=Mount?FVector(-11.,0.,H*.5+16.):Wire?
            ACStorePort(O.acStore,Packs)+FVector(0.,Sign*4.,MaxAC?solar::acrack::top:6.):FVector(MaxAC?-8.:7.,MaxAC?41.5:Sign*31.,S==Stage::Place?51.:35.);
        Aim=Base+Q.RotateVector(Target);
        Eye=Aim+Q.RotateVector(Mount?FVector(-177.,Sign*94.,Rise)*std::max(1.,(H+40.)/115.):Wire?
            (MaxAC?FVector(-10.,46.,std::max(80.,Rise)):FVector(O.acStore?-48.:8.,Sign*117.,Rise)):
            FVector(-125.,Sign*47.,Rise));
        if(S==Stage::Isolate && O.extendAC())
        {
            const double R=UpgradeEase(Pawn.UpgradeT,.29,.50);
            const auto Socket=Base+Q.RotateVector(ACStorePort(O.acStore,View.packs)+
                              FVector(0.,4.,solar::acrack::top));
            Aim=FMath::Lerp(Aim,Socket,R);
            Eye=FMath::Lerp(Eye,Socket+Q.RotateVector({-10.,46.,std::max(80.,Rise)}),R);
        }
    }
    Look=(Aim-Eye).Rotation();
    return true;
}
