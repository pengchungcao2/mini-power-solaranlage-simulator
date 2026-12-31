// The AC branch has no PV input. Its base and meter use a separate rack,
// and the same grid socket drives placement, reconnection and the lab model.
#include "SolarLabFlowMix.inl"
static int ACModule(int Id)
{
    return Id==1?9:Id==2?solar::Flow2400::pack:Id==solar::solarbankMaxAC?solar::bp7000Pack:
        solar::streamACHeads(Id)?5:-1;
}
static double ACModuleX(int Id)
{
    // Keep the front fascia flush with the narrower expansion module.
    return solar::streamACHeads(Id)?solar::acrack::streamShift-1.:
        Id==2?(solar::Flow2400::packDepth-solar::Flow2400::depth)*.5:
        Id==solar::solarbankMaxAC?solar::maxbank::packOffset(true):0.;
}
static double ACStackRise(int Id,int Packs)
{
    const int Count=solar::streamACHeads(Id)>1?solar::streamPacksAt(Id,Packs,0):Packs;
    return Count*solar::packPitch(ACModule(Id));
}
static double ACHeadY(int Id,int Index)
{
    return (Index-.5*(solar::streamACHeads(Id)-1))*55.;
}
static double ACStoreHeight(int Id,int Packs=0)
{
    if(Id==solar::solarbankMaxAC) return SolarMaxHeight(true,Packs);
    return ACStackRise(Id,Packs)+(Id==0?48.9:Id==1?19.4+8.8:Id==2?29.4:Id<=5?82.:85.585);
}

static FVector ACStorePort(int Id,int Packs=0)
{
    if(Id==solar::solarbankMaxAC) return SolarMaxACPort(true,Packs);
    if(Id==4 || Id==5){
        const auto& Model=solar::labModels[solar::labIndex(Id==4?"sf3000mixacplus":"sf4000mixacplus")];
        const auto Port=solar::labGridPort(Model);
        return {Port.x,Model.width*.5,Port.height};
    }
    // The local height includes only packs below the plugged head.
    const double Lift=ACStackRise(Id,Packs);
    if(solar::streamACHeads(Id)>1)return {4.3,16.4,68.+Lift};
    return Id==0?FVector(14.35+solar::acrack::streamShift,10.1,45.1+Lift):
           Id==1?FVector(-4.9,-20.5,23.62+Lift):FVector(7.18,-16.3,19.17+Lift);
}

void ACStoreUnit(int Id,FVector Base,FQuat Q,bool On,int Packs=0,bool PackOnly=false)
{
    using namespace solarpaint;
    static_assert(solar::acStoreCount==8);
    if(Id==solar::solarbankMaxAC) { SolarMaxUnit(Base,Q,true,On,Packs); return; }
    if(Id==4 || Id==5){
        MixHousing(solar::labModels[solar::labIndex(Id==4?"sf3000mixacplus":"sf4000mixacplus")],Base,Q,On);
        return;
    }
    if(solar::streamACHeads(Id)>1){
        StreamGatewayGroup(Id,Base,Q,On,Packs);
        return;
    }
    const double H=ACStoreHeight(Id);
    const bool Eco=Id==0,Stack=Id==1;
    if(!Stack && Packs>0){
        const int Pack=ACModule(Id);
        for(int I=0;I<Packs;++I)
            UpgradeModule(Base+Q.RotateVector({ACModuleX(Id),0.,I*solar::packPitch(Pack)}),Q,Pack,On);
        Base+=Q.GetAxisZ()*ACStackRise(Id,Packs);
    }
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
        // Stack only the AB3000X shells, never the controller or its grid
        // lead. The AC+ and a normal installation still use one enclosure.
        for(int Layer=0;Layer<=(Stack?Packs:0);++Layer)
        {
            if(Layer>0){
                Base+=Q.GetAxisZ()*Joint;
                Shell(0.,.26,D-1.6,W-1.6,.47,.86,Graphite);
            }
            Shell(0.,(Joint+.42)*.5,D,W,Joint-.62,1.44,Stack?0x8e939d:0xabb1ba);
            Shell(0.,Joint-.28,D+.05,W+.14,.7,.98,Smoked);
            if(!Stack)break;
            for(double A:{-1.,1.}){
                for(double End:{-1.,1.})Block(-2.+6.2*End,A*(Half+1.63),Joint-1.88,2.,3.47,1.69,0x30b499);
                Block(-2.,A*(Half+2.97),Joint-1.88,14.4,.81,1.69,0x30b499);
                Block(-2.,A*(Half+3.33),Joint-1.78,10.4,.11,.44,Graphite);
            }
            Block(Front-.05,0.,Joint-5.3,.12,W-2.6,.34,Graphite);
            Block(Front-.06,0.,5.3,.12,W-2.6,.23,0xcbcfd2);
            DeviceLettering(At,"ZENDURE",Front-.13,0.,9.85,1.41,0.,0xe9ecec);
        }
        if(PackOnly){
            Block(0.,0.,Joint-.11,18.3,19.6,.24,Graphite);
            return;
        }
        Shell(X,(H+Joint)*.5,HeadD,W,H-Joint-.16,1.36,0xb0b5be);
        Shell(X,H-.19,HeadD+.16,W+.37,.38,1.36,0xc0c4ca);
        if(Stack)
        {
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

// The Gateway sits behind and above the tallest STREAM. Each rear outlet
// keeps its own branch and insertion collar, even on an uneven stack.
struct FStreamLift
{
    int Before;
    double Take,Lock,Traverse,Lower;
};
void StreamGatewayGroup(int Id,FVector Base,FQuat Q,bool On,int Packs,const FStreamLift* Lift=nullptr,
                        int ExistingHeads=0,double Move=1.)
{
    using namespace solarpaint;
    auto At=[&](double X,double Y,double Z){return Base+Q.RotateVector({X,Y,Z});};
    const int Heads=solar::streamACHeads(Id);
    auto Rise=[&](int Stack){
        if(!Lift)return 0.;
        const int Delta=solar::streamPacksAt(Id,Packs,Stack)-solar::streamPacksAt(Id,Lift->Before,Stack);
        return Delta>0?(solar::packPitch(5)*Delta+10.)*Lift->Take-10.*Lift->Lock:0.;
    };
    const int Installed=Lift?Lift->Before:Packs;
    double HubZ=72.9;
    for(int I=0;I<Heads;++I)
        HubZ=std::max(HubZ,72.9+solar::streamPacksAt(Id,Installed,I)*solar::packPitch(5)+Rise(I));
    const auto Hub=At(12.,0.,HubZ);
    for(double S:{-1.,1.}){
        Part(At(17.85,S*18.6,HubZ*.5),{2.4,2.1,HubZ},Iron,Q);
        Part(At(17.71,S*18.6,HubZ),{2.14,3.8,8.2},Zinc,Q);
    }
    UpgradeDock(Hub,Q,1,Heads,On);
    for(int I=0;I<Heads;++I){
        const int Modules=solar::streamPacksAt(Id,Installed,I);
        const bool Moving=ExistingHeads && Move<1.;
        const double Travel=Moving && I>=ExistingHeads?1.-UpgradeEase(Move,.32,1.):0.;
        const double Y=Moving && I<ExistingHeads?
            FMath::Lerp((I-.5*(ExistingHeads-1))*55.,ACHeadY(Id,I),UpgradeEase(Move,0.,.32)):ACHeadY(Id,I);
        const auto Seat=At(-38.*Travel,Y,Rise(I)+8.*Travel+18.*std::sin(Travel*UE_PI));
        ACStoreUnit(0,Seat,Q,On,Modules);
        if(Moving)continue;
        if(Lift){
            const int Incoming=solar::streamPacksAt(Id,Packs,I)-Modules;
            for(int J=0;J<Incoming;++J)
                UpgradeModule(At(ACModuleX(0)-54.*(1.-Lift->Traverse),ACHeadY(Id,I),
                    J*solar::packPitch(5)+5.*(1.-Lift->Lower)),Q,5,false);
        }
        const int Port=Heads==3 && I>0?3-I:I;
        const auto Head=Seat+Q.RotateVector(ACStorePort(0,Modules));
        const auto Inlet=Hub+Q.RotateVector(UpgradePort(1,Port));
        const auto F=Q.GetAxisX(),Up=Q.GetAxisZ();
        const auto Start=Head+F*3.86,End=Inlet-F*3.9;
        Beam(Head+F*1.41,Start,2.84,Graphite,true);
        Beam(Start-F*.73,Start,3.03,UpgradeBand(Port),true);
        Beam(Inlet,End,3.09,Graphite,true);
        Beam(Inlet-F*.78,Inlet-F*1.48,3.24,UpgradeBand(Port),true);
        const auto Bend=At(.42,ACHeadY(Id,I)+8.,HubZ-17.5);
        UpgradeLead(Start,Start+F*2.7+Up*4.,Bend+F*15.,Bend,1.08,Graphite);
        UpgradeLead(Bend,Bend-F*6.,End-F*8.-Up*3.,End,1.08,Graphite);
    }
}

// Illustrative levelling frame only, not a real roof installation detail.
// The two cross rails carry four jacks. Show the frame passing through
// the tile covering to the backing, instead of balancing on four tiles.
void ACStoreRoofFrame(FVector Foot,double Slope)
{
    using namespace solarpaint;
    constexpr double X=solar::acrack::legX,Y=solar::acrack::legY;
    const auto Pitch=Tilt(Slope);
    const auto Normal=Pitch.GetAxisZ();
    for(double Row:{-X,X})
    {
        const auto Datum=Foot+FVector(Row,0.,-solar::maxbank::clearance(Slope,Row));
        const auto Rail=Datum+Normal*2.18;
        Part(Rail,{4.8,58.,1.5},Iron,Pitch);
        Part(Rail+Normal*.73,{5.3,57.84,.28},Zinc,Pitch);
        const bool Downhill=Row*Slope<0.;
        const double Upright=Row+Normal.X*2.93;
        if(Downhill) Part(Foot+FVector(Upright,0.,3.55),{3.1,2.*Y,3.54},Iron);
        for(double K:{-1.,1.})
        {
            const auto Bracket=Datum+FVector(0.,24.*K,0.);
            Part(Bracket+Normal*.06,{6.1,8.5,2.85},Rubber,Pitch);
            Beam(Bracket-Normal*3.8,Bracket+Normal*3.25,2.4,Zinc,true);
            Beam(Bracket+Normal*3.18,Bracket+Normal*3.71,1.51,Iron,true);
            const auto Lower=Datum+FVector(0.,Y*K,0.)+Normal*2.93;
            const auto Upper=Foot+FVector(Upright,Y*K,2.04);
            Beam(Lower,Upper,2.98,Zinc,true);
            if(!Downhill)continue;
            const auto Collar=FMath::Lerp(Lower,Upper,.61);
            Beam(Lower,Collar,3.63,Iron,true);
            Beam(Collar,Collar+FVector(0.,0.,.86),3.88,Zinc,true);
            const auto Joint=FMath::Lerp(Lower,Upper,.13);
            Beam(Joint,Foot+FVector(0.,Y*K,2.48),1.85,Iron);
            Beam(Joint,Foot+FVector(Upright,0.,2.55),1.66,Zinc);
        }
    }
}

static double ACPostY(int Id)
{
    if(Id==solar::solarbankMaxAC)return solar::acrack::maxPostY;
    if(solar::streamACHeads(Id)>1)return 27.5*(solar::streamACHeads(Id)-1)+24.;
    return (Id==1 || Id==2)?-solar::acrack::postY:solar::acrack::postY;
}
static FVector ACStoreCradle(int Id=solar::solarbankMaxAC)
{
    return FVector(Id==solar::solarbankMaxAC?5.2:1.6,ACPostY(Id),27.);
}
static FVector ACStoreMoveToClip(int Id,FVector Start,FVector End,double Park,FVector Front,FVector Up)
{
    if(Id==solar::solarbankMaxAC)
        return FMath::Lerp(Start,End,Park)+Front*(FVector::DotProduct(End-Start,Front)*Park*(1.-Park));
    // Swing clear of the cabinet before lowering the lead. At the top
    // keep the STREAM's rear connector behind the head for the first turn.
    const auto Elbow=End+Up*FVector::DotProduct(Start-End,Up);
    const double Across=UpgradeEase(Park,0.,.55);
    const auto Clear=FMath::Lerp(Start,Elbow,Across);
    const auto Upper=Id==0?Clear+Front*(FVector::DotProduct(Start-Elbow,Front)*
        (Across-UpgradeEase(Park,.31,.55))):Clear;
    return FMath::Lerp(Upper,End,UpgradeEase(Park,.55,1.));
}
// On tall stacks the inlet is well above the switch. Finish operating
// the lever before moving the eye, then take hold of the plug.
static constexpr double ACSwitchOff=.39,ACGraspPlug=.59,ACClearSocket=.75;
static double ACStorePark(double T,bool Disconnect)
{
    return Disconnect?UpgradeEase(T,ACClearSocket,.94):1.-UpgradeEase(T,.02,.31);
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
    const bool Multi=solar::streamACHeads(Id)>1;
    const double Spread=Multi?ACHeadY(Id,solar::streamACHeads(Id)-1):0.;
    const bool Levelled=MaxAC && Slope!=0.;
    if(Levelled)ACStoreRoofFrame(Foot,Slope);
    Block(0.,0.,solar::acrack::top-.85,2.*solar::acrack::halfDepth,
        Multi?2.*(Spread+18.):MaxAC?72.:2.*solar::acrack::halfShelf,1.7,Zinc);
    if(Multi)for(double S:{-1.,1.}){
        const double FootY=S*(Spread+9.);
        if(Wall){
            Block(solar::acrack::wallX-1.7,FootY,27.,3.4,4.,53.,Iron);
            Beam(At(21.3,FootY,1.56),At(-14.,FootY,5.3),2.73,Zinc);
        }else{
            Block(.3,FootY,.89,41.,5.2,1.78,Rubber);
            Block(.3,FootY,3.54,41.,4.22,3.54,Iron);
        }
    }
    for(double A:{-1.,1.}){
        if(Wall && !MaxAC){
            Block(solar::acrack::wallX-1.7,A*16.,27.,3.4,4.,53.,Iron);
            Beam(At(21.3,A*16.,1.56),At(-14.,A*16.,5.3),2.73,Zinc);
        }else{
            if(!Levelled){
                const double Gap=MaxAC?solar::maxbank::clearance(0.,0.):0.;
                Block(.3,A*16.,(1.78-Gap)*.5,41.,5.2,1.78+Gap,Rubber);
            }
            Block(.3,A*solar::acrack::legY,3.54,41.,4.22,3.54,Iron);
        }
    }
    // The outdoor post carries only the AC isolator. Keep the A17E2 side port clear.
    const double Y=ACPostY(Id),Sign=Y>0.?1.:-1.;
    const double Shift=MaxAC?-17.:0.;
    Block(17.+Shift,Y,21.,4.,5.4,41.,Zinc);
    Block(17.+Shift,Multi?Y-6.:MaxAC?34.:Sign*28.,4.4,3.8,18.,2.6,Iron);
    Block(12.9+Shift,Y,31.,7.,10.8,15.2,White);
    Block(9.26+Shift,Y,31.,.6,6.8,10.5,Graphite);
    if(MaxAC || Park>0.){
        // An open clip on the back of the switch post holds the loose
        // plug, well away from the lower, covered outlet on the case.
        const auto Seat=ACStoreCradle(Id);
        Block(Seat.X-.5,Y+1.2,Seat.Z-2.06,5.7,1.8,.84,Iron);
        if(!MaxAC)Block(6.,Y+1.2,Seat.Z-2.06,6.8,1.8,.84,Iron);
        for(double K:{-1.,1.})Block(Seat.X+K*2.,Y+1.2,Seat.Z-.78,.65,1.8,1.8,Rubber);
    }
    const auto Lever=At(7.84+Shift,Y,34.-6.*Isolate);
    Part(Lever,{3.,5.2,3.8},Isolate>.5?Gold:Mint,Q);
    if(Hands && (Plug<0. || LeverTask)){
        const bool Uphill=MaxAC && Slope<0.;
        const auto Arm=Uphill?-F*20.+Side*15.+Up*19.:-F*26.+Side*15.-Up*9.;
        ReplacementGlove(Lever-F*3.,F,Up,1,Arm,Uphill?-8.:9.);
    }
    if(Plug<0.)return;
    const auto Axis=Id==0?F:Multi?-F:Side*Sign;
    const auto Port=Foot+Up*solar::acrack::top+Q.RotateVector(ACStorePort(Id,Packs));
    // Disconnect before lifting. The service lead rests behind the switch
    // while the stack moves, independent of the number of incoming packs.
    // The MAX inlet datum already includes the socket collar. Clear it
    // axially before descending into the clip. Other sockets project 1.46.
    // Centre the pin while it is still outside the collar. Keep the
    // remaining insertion (and the start of removal) purely axial.
    const auto Loose=MaxAC || Multi?Port+Axis*(5.9*(1.-Plug)):
                          Port+Axis*(1.46+2.6*(1.-Plug))+Up*(1.45*(1.-UpgradeEase(Plug,0.,.40)));
    const auto Dock=Foot+Q.RotateVector(ACStoreCradle(Id));
    // Arrive vertically between the two jaws, clear of the outer lip.
    const auto Tip=ACStoreMoveToClip(Id,Loose,Dock,Park,F,Up);
    const auto Exit=Tip+Axis*4.;
    Beam(Tip,Exit,3.1,Graphite,true);
    Beam(Tip+Axis*.4,Tip+Axis*1.14,3.28,Plug>.99?Mint:Gold,true);
    Beam(Tip-Axis*1.4,Tip,2.38,Iron,true);
    // The rear-fed bend stays in front of the vertical wall rail. Both
    // service loops enter the isolator from below through a separate gland.
    const auto End=At(12.9+Shift,Y,21.8);
    Beam(End-Up*.22,End+Up*1.68,2.1,Iron,true);
    if(Multi){
        const auto Bend=At(-6.,Y,ACStoreHeight(Id,Packs)+solar::acrack::top-22.);
        const auto Turn=FMath::Lerp(Bend,At(-6.,Y,15.),UpgradeEase(Park,.55,1.));
        UpgradeLead(Exit,Exit-F*8.,Turn+Up*(1.-Park)*7.,Turn,1.12,Graphite);
        UpgradeLead(Turn,Turn-Up*7.,End-Up*12.,End,1.12,Graphite);
    }else if(MaxAC){
        // Pass around the outside edge of the switch post. A straight
        // return to the gland would run through the steel upright.
        const auto Turn=At(0.,Y+4.7,14.);
        UpgradeLead(Exit,Exit+Side*(1.6+5.4*Plug),Turn+F*5.,Turn,1.12,Graphite);
        UpgradeLead(Turn,Turn-F*4.2,End-Up*8.,End,1.12,Graphite);
    }else{
        const auto Turn=Id==0?At(13.5,Y-8.,16.):At(-1.,Y-Sign*4.,13.);
        UpgradeLead(Exit,Exit+Axis*(Id==0?1.:3.),Turn-Side*(Sign*5.)-Up*1.5,Turn,1.12,Graphite);
        UpgradeLead(Turn,Turn+Side*(Sign*4.)+Up*1.2,End-Up*9.,End,1.12,Graphite);
    }
    // Reach down from the open top of the rear gap instead of putting the
    // operator's forearm behind the masonry. Side plugs stay front-accessible.
    if(Hands && !LeverTask){
        if(Id==0) ReplacementGlove(Exit+F*.35,(Side-Up*.92).GetSafeNormal(),Up,1,
                                   -Side*30.-F*10.+Up*7.,5.);
        else if(Multi)ReplacementGlove(Exit-F*.65,F,Up,1,-F*31.+Side*7.,5.);
        else if(MaxAC || Id==4 || Id==5){
            // Grasp the strain relief behind the barrel. Keep the socket
            // and its indicator in view throughout the mating stroke.
            ReplacementGlove(Exit+Side*3.4-F*.72-Up*1.1,(-Side+F*.17-Up*.14).GetSafeNormal(),
                             Up,-1,Side*26.-F*18.+Up*3.,3.);
        }
        else ReplacementGlove(Exit-Side*1.3-F*1.7,(Side+F*.28).GetSafeNormal(),Up,1,
                              -Side*26.-F*18.-Up*5.,8.);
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
    return U.offer.addAC() && U.offer.commissionsMeter() && U.phase==solar::UpgradePhase::Place && Pawn.UpgradeTask==1;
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
void ACStoreLift(FVector Base,FQuat Q,double Height,bool LowerCarrier=false,double Half=33.5)
{
    using namespace solarpaint;
    auto At=[&](double X,double Y,double Z){return Base+Q.RotateVector({X,Y,Z});};
    constexpr int Paint=0xe6a026;
    const double Jaw=Half+1.28;
    const double Grip=Height-12.,Bar=Height+9.;
    for(double K:{-1.,1.})
    {
        const double Y=Jaw*K;
        Part(At(-6.,K*(Half+.3),Grip),{8.,.6,7.},Rubber,Q);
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
        Beam(At(-6.,Y,Grip),At(-6.,K*(Jaw+.9),Grip),1.85,Zinc,true);
    }
    if(!LowerCarrier)
    {
        Part(At(-6.,0.,Bar),{3.6,2.*Half+4.,2.9},Paint,Q);
        Part(At(-6.,0.,Bar+15.),{3.,5.,4.},Iron,Q);
        Beam(At(-6.,0.,Bar+17.),At(-6.,0.,Bar+260.),.85,Graphite,true);
    }
}

// Use the very same front crease as UpgradeCarton, including the short
// final sleeve on a multi-pack delivery. The hands clear the lid as it
// folds back, then follow the outer edge down towards the pallet.
static double ACStoreFlap(double T){return solarmotion::CartonFold(T,-1.).Face*UE_PI*.5;}
void ACStoreUnwrap(const solar::UpgradeOffer& Offer,FVector Box,double T)
{
    const double Reach=UpgradeEase(T,.01,.08)*(1.-UpgradeEase(T,.72,.92));
    if(Reach<=.001)return;
    const double H=UpgradeBoxHeight(Offer,T),D=UpgradeBoxDepth(Offer),Fold=ACStoreFlap(T);
    const double Pull=UpgradeEase(T,.09,.26)*(1.-UpgradeEase(T,.35,.47));
    const double X=-D*.5-3.85-(H-1.45)*std::sin(Fold)-Pull*(D*.5+3.)-48.*(1.-Reach);
    const double Y=22.-5.*UpgradeEase(T,.09,.24);
    const double Z=1.45+(H-1.45)*std::cos(Fold)-std::min(9.,H*.25)*(1.-UpgradeEase(T,.22,.46))+3.4*std::sin(Fold);
    // Swing each upper arm back at constant length as the hands descend.
    // There is less floor clearance for parcels delivered without a skid.
    const double FloorGap=Z+(Offer.pallet()?12.:0.);
    const double ElbowDrop=std::min(13.,FloorGap-9.);
    const double Drop=std::min(23.,FloorGap-ElbowDrop-8.5);
    for(int Hand:{-1,1})
        ReplacementGlove(Box+FVector(X,Hand*Y,Z),FVector::ForwardVector,FVector::UpVector,Hand,
                         FVector(-std::sqrt(33.*33.-Drop*Drop),-Hand*3.,-Drop),ElbowDrop);
}

static FVector ACStoreLanding(double Travel,double Approach)
{
    const double Run=38.*Travel;
    return {-Run,0.,solar::acrack::top+8.*Travel+Run*Approach+18.*std::sin(Travel*UE_PI)};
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
        if(solar::streamACHeads(O.acStore)>1){
            const int Columns=ACDeliveryColumns(O),Incoming=O.addAC()?O.quantity:0;
            for(int I=0;I<Columns;++I){
                const int Layers=O.newPacks()/Columns+int(I<O.newPacks()%Columns);
                const auto Seat=Bottom+FVector(0.,(I-.5*(Columns-1))*33.5,0.);
                if(I<Incoming)ACStoreUnit(0,Seat,FQuat::Identity,false,Layers);
                else for(int J=0;J<Layers;++J)
                    UpgradeModule(Seat+FVector(0.,0.,J*solar::packPitch(5)),FQuat::Identity,5,false);
            }
            if(O.streamACGateway()){
                const double Lift=((O.newPacks()+Columns-1)/Columns)*solar::packPitch(5);
                Part(Bottom+FVector(0.,0.,54.56+Lift),{26.,46.,11.31},0xd8bc90);
                UpgradeDock(Bottom+FVector(0.,0.,72.9+Lift),FQuat::Identity,1,0.,false);
            }
        }
        else if(O.extendAC()) UpgradeIncoming(O,Bottom,false);
        else ACStoreUnit(O.acStore,Bottom,FQuat::Identity,false,O.newPacks());
        ACStoreUnwrap(O,Box,T);
        return true;
    }
    auto Work=B;
    ACStoreWorkSite(Work);
    if(solar::Build::indoor(B.unitAnchor().face)) DeviceBody(Work,&G,true,nullptr);
    const bool Replacing=(O.replacesStorage() || O.streamACUpgrade()) && S==Stage::Isolate;
    if(!Replacing)
    {
        Work.acStore=O.acStore;
        Work.acStoreOffset=O.acStoreOffset;
    }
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
    const bool AtLever=Disconnect && T<=ACSwitchOff;
    const double Plug=Disconnect?1.-UpgradeEase(T,ACGraspPlug,ACClearSocket):ReturnCable?UpgradeEase(T,.31,.88):
        Extend && S==Stage::Place?0.:S>Stage::Reconnect?1.:S==Stage::Reconnect?Move:-1.;
    const double Park=Disconnect || ReturnCable?ACStorePark(T,Disconnect):
        Extend && S==Stage::Place?1.:0.;
    const bool Hands=T>.025 && T<(Disconnect?.95:.91) && (!Disconnect || AtLever || T>=ACGraspPlug);
    if(Replacing)
    {
        const double Release=UpgradeEase(T,.48,.92);
        ACStoreStand(B.acStore,Foot,Q,Wall,UpgradeEase(T,.08,.42),1.-Release,T>.04 && T<.42,B.packs,Slope);
        ACStoreUnit(B.acStore,Foot+Up*solar::acrack::top,Q,T<.25,B.packs);
        if(B.solarbankMaxACStore()) ACStoreSupport(Foot,Q,Wall,B.packs,true);
        return true;
    }
    const int Packs=((O.extendAC() || O.streamACUpgrade())?B.packs:0)+O.newPacks();
    const int Heads=solar::streamACHeads(O.acStore);
    const double Half=O.acStore==solar::solarbankMaxAC?33.5:Heads?14.75:O.acStore==1?20.5:O.acStore==2?16.3:23.1;
    ACStoreStand(O.acStore,Foot,Q,Wall,Disconnect?UpgradeEase(T,.06,ACSwitchOff):S==Stage::Isolate?Move:1.,Plug,
        Hands && (S==Stage::Isolate || S==Stage::Reconnect),Disconnect?B.packs:Packs,Slope,Park,AtLever);
    // On the rear pitch the approach from -X runs uphill. Lift the
    // carrier and head by the same extra rise until the tray is reached.
    const double Approach=Work.solarbankMaxACStore() && Slope<0.?-std::tan(Slope*solar::rad):0.;
    if(O.extendAC() && S<=Stage::Place)
    {
        // Lift the existing tower and slide the add-ons under it. The
        // original microinverters remain on their own brackets throughout.
        const FUpgradeLiftPose Lift(S==Stage::Place?T:0.);
        const auto Seat=Foot+Up*solar::acrack::top;
        const double Run=54.*(1.-Lift.Traverse);
        if(Heads>1){
            if(S==Stage::Isolate) ACStoreUnit(O.acStore,Seat,Q,false,B.packs);
            else{
                const FStreamLift Pose{B.packs,Lift.Take,Lift.Lock,Lift.Traverse,Lift.Lower};
                StreamGatewayGroup(O.acStore,Seat,Q,false,Packs,&Pose);
                for(int I=0;I<Heads;++I){
                    const int Existing=solar::streamPacksAt(O.acStore,B.packs,I);
                    const int Added=solar::streamPacksAt(O.acStore,Packs,I)-Existing;
                    if(!Added)continue;
                    const auto Tower=Seat+Side*ACHeadY(O.acStore,I);
                    const double Rise=Added*solar::packPitch(5);
                    if(Lift.Lock<1.)ACStoreLift(Tower+Up*Lift.HeadRise(Rise),Q,ACStoreHeight(0,Existing),true,Half);
                    if(Lift.Lower<1.)ACStoreLift(Tower+F*(ACModuleX(0)-Run)+Up*(5.*(1.-Lift.Lower)),Q,Rise,true,Half);
                }
            }
            return true;
        }
        if(Work.solarbankMaxACStore())ACStoreSupport(Foot,Q,Wall,Lift.Take>0.?Packs:B.packs,Lift.Take==0. || Lift.Lock>=1.);
        const auto Raised=Seat+Up*(Lift.HeadRise(UpgradeAddedHeight(O))+Approach*Run*Lift.Take);
        ACStoreUnit(O.acStore,Raised,Q,false,B.packs);
        if(S==Stage::Place)
        {
            const auto Added=Seat+F*(ACModuleX(O.acStore)-Run)+Up*(5.*(1.-Lift.Lower)+Approach*Run);
            if(Lift.Lock<1.)ACStoreLift(Raised,Q,ACStoreHeight(O.acStore,B.packs),false,Half);
            if(Lift.Lower<1.)ACStoreLift(Added,Q,UpgradeAddedHeight(O),true,Half);
            for(int I=0;I<O.newPacks();++I)
                UpgradeModule(Added+Up*(I*UpgradePitch(O.newPack())),Q,O.newPack(),false,I+1==O.newPacks() && Lift.Lock<.7);
        }
        return true;
    }
    if(Work.solarbankMaxACStore())
        ACStoreSupport(Foot,Q,Wall,Packs,S>=Stage::Place && (!Mount || Move>=1.));
    if(S>=Stage::Place){
        if(Mount && O.streamACUpgrade() && Move<1.){
            const int Existing=O.streamACPrevious();
            StreamGatewayGroup(O.acStore,Foot+Up*solar::acrack::top,Q,false,Packs,nullptr,Existing,Move);
            const auto Added=Foot+Q.RotateVector(ACStoreLanding(1.-UpgradeEase(Move,.32,1.),0.));
            for(int I=Existing;I<Heads;++I)
                ACStoreLift(Added+Side*ACHeadY(O.acStore,I),Q,ACStoreHeight(0,solar::streamPacksAt(O.acStore,Packs,I)),true,Half);
            return true;
        }
        const double Travel=Mount?1.-Move:0.;
        const auto Base=Foot+Q.RotateVector(ACStoreLanding(Travel,Approach));
        ACStoreUnit(O.acStore,Base,Q,false,Packs);
        if(Mount && (Work.solarbankMaxACStore() || O.acStore>=4 || Packs)){
            if(Move<1.){
                if(Heads>1){
                    for(int I=0;I<Heads;++I)ACStoreLift(Base+Side*ACHeadY(O.acStore,I),Q,
                        ACStoreHeight(0,solar::streamPacksAt(O.acStore,Packs,I)),true,Half);
                }else ACStoreLift(Base,Q,ACStoreHeight(O.acStore,Packs),false,Half);
            }
        }
        else if(Mount && T<1.)for(int Hand:{-1,1}){
            const double Release=UpgradeEase(T,.88,1.);
            const double GripY=O.acStore==0?16.:O.acStore==1?23.5:17.3;
            const double GripZ=O.acStore==1?17.6:ACStoreHeight(O.acStore,Packs)-3.4;
            const double GripX=O.acStore==0?solar::acrack::streamShift-3.:-3.;
            const auto Grip=Base+Side*((GripY+4.*Release)*Hand)+Up*GripZ+F*(GripX-65.*Release);
            ReplacementGlove(Grip,F,Up,Hand,-F*31.-Side*(Hand*4.)-Up*8.,10.);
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
        // Keep the near flap and both wrists between the controls. Track
        // the working edge, then reveal the full stack after the release.
        const double T=Pawn.UpgradeT,Full=UpgradeBoxHeight(O),H=UpgradeBoxHeight(O,T);
        const double Reveal=UpgradeEase(T,.78,1.),Travel=H*std::sin(ACStoreFlap(T));
        const double Focus=std::max(H-18.,H*.54)-.22*Travel;
        Aim=Center+FVector(-.26*Travel*(1.-Reveal),6.,(O.pallet()?12.:0.)+FMath::Lerp(Focus,Full*.54,Reveal));
        Eye=Aim+FVector(-163.,-30.,118.)*FMath::Lerp(1.,std::max(1.,Full/68.),Reveal);
        if(Pad.pickup)PickupEye(Center,Aim,Eye);
    }else{
        auto View=G.cfg;
        ACStoreWorkSite(View);
        const bool Replacing=(O.replacesStorage() || O.streamACUpgrade()) && S==Stage::Isolate;
        if(!Replacing)
        {
            View.acStore=O.acStore;
            View.acStoreOffset=O.acStoreOffset;
        }
        const auto Face=View.acStoreAnchor().face;
        const auto Q=View.solarbankMaxACStore()?FQuat::Identity:solarpaint::Tilt(View.inclination(Face));
        const auto Base=solarpaint::P(View.acAt(0.,0.,0.));
        const bool Mount=S==Stage::Place && !Pawn.UpgradeTask;
        const bool Wire=S==Stage::Reconnect;
        const bool MaxAC=View.solarbankMaxACStore();
        const int Packs=Replacing?View.packs:((O.extendAC() || O.streamACUpgrade())?View.packs:0)+O.newPacks();
        const double Sign=ACPostY(View.acStore)<0.?-1.:1.;
        const bool Multi=solar::streamACHeads(View.acStore)>1;
        const double H=ACStoreHeight(View.acStore,Packs);
        const bool Terrace=Face==solar::Face::Terrace,Rear=Face==solar::Face::Rear;
        const double BackPitch=MaxAC && Rear?-std::tan(View.inclination(Face)*solar::rad):0.;
        const auto OverSocket=Multi?FVector(-91.,44.,59.):FVector(-10.,46.*Sign,Terrace?162.:80.);
        auto WireTarget=[&](int Stack,bool Disconnect){
            const auto Socket=ACStorePort(O.acStore,Stack)+FVector(0.,Sign*4.,MaxAC?solar::acrack::top:6.);
            if(!O.extendAC())return Socket;
            const double Progress=ACStorePark(Pawn.UpgradeT,Disconnect);
            return ACStoreMoveToClip(View.acStore,Socket,ACStoreCradle(View.acStore)+FVector(0.,2.,2.),
                                     Progress,FVector::ForwardVector,FVector::UpVector);
        };
        if(Mount && MaxAC){
            // See over the uphill edge of the rear pitch as well as the
            // raised carrier. The tower itself stays vertical.
            const double Rise=Terrace?162.:std::max(81.,177.*BackPitch+32.);
            Aim=Base+FVector(-11.,0.,H*.5+16.+BackPitch*24.);
            Eye=Aim+FVector(-177.,94.,Rise)*std::max(1.,(H+40.)/115.);
        }else if(Mount && (O.extendAC() || Multi || View.acStore>=4 || Packs)){
            Aim=Base+Q.RotateVector({-12.,0.,H*.5+14.});
            Eye=Aim+Q.RotateVector(FVector(-192.,74.*Sign,104.)*std::max(1.,(H+34.)/118.));
        }else if(Mount){
            const double Travel=1.-UpgradeEase(Pawn.UpgradeT,.06,.88);
            Aim=Base+Q.RotateVector(ACStoreLanding(Travel,0.)+FVector(-7.,0.,H*.68+1.));
            Eye=Aim+Q.RotateVector(Rear?FVector(-118.,Sign*3.,85.):FVector(-120.,Sign*13.,105.));
        }else if(Wire){
            Aim=Base+Q.RotateVector(WireTarget(Packs,false));
            Eye=Aim+Q.RotateVector(MaxAC || View.acStore>=4?OverSocket:O.acStore?FVector(-25.,-66.,65.):FVector(6.,-52.,75.));
        }else{
            Aim=Base+Q.RotateVector({MaxAC?-8.:7.,ACPostY(View.acStore),S==Stage::Place?51.:35.});
            Eye=Aim+Q.RotateVector(!MaxAC?FVector(-99.,Sign*11.,72.):Rear?FVector(-64.,17.,93.):
                                   FVector(-125.,47.,Terrace?162.:48.));
        }
        if(S==Stage::Isolate && O.extendAC())
        {
            const double R=UpgradeEase(Pawn.UpgradeT,ACSwitchOff,ACGraspPlug);
            const auto Socket=Base+Q.RotateVector(WireTarget(View.packs,true));
            Aim=FMath::Lerp(Aim,Socket,R);
            Eye=FMath::Lerp(Eye,Socket+Q.RotateVector(OverSocket),R);
        }
    }
    Look=(Aim-Eye).Rotation();
    return true;
}
