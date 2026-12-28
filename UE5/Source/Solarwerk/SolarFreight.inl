// The loose unit and the installed one share the same enclosure, lettering
// and connectors. Cache only local primitive poses, never a world or actor.
FVector PackedDevice(const solar::Build& B,int Unit,const solartruck::Tray& Slot,FVector Base,FQuat Rotation,int Dock=-1)
{
    struct FInsert
    {
        TMap<int32,TArray<FTransform>> Parts;
        FBox Bounds=FBox(ForceInit);
    };
    static TMap<int32,FInsert> Inserts;
    // A MAP0 kit shares its numeric unit ID across five inverter ratings.
    // The nameplate in a later order must not reuse an earlier rating.
    const int Rating=solar::mapSeries::has(Unit)?B.map0KW():0;
    FInsert& Insert=Inserts.FindOrAdd(Dock>=0?-Dock-1:Unit+solar::deviceCount*(B.strings()+16*Rating));
    if(!Insert.Parts.Num()){
        // Front towards the observer. The 2WB is packed cooling side up.
        FQuat Face(FVector::RightVector,.5*UE_PI);
        if(Unit==0) Face=Face*FQuat(FVector::UpVector,UE_PI);
        const FUpgradeSample Loose{Unit,FVector::ZeroVector,Face,false,-1,true};
        Swap(Queue,Insert.Parts);
        if(Dock>=0) UpgradeDock(FVector::ZeroVector,Face,Dock,0.,false);
        else DeviceBody(B,nullptr,true,&Loose);
        Swap(Queue,Insert.Parts);
        // Include the outer tips of every connector and fin. All equipment
        // parts use 100 cm engine primitives, including round parts.
        for(const auto& Group:Insert.Parts) for(const auto& Pose:Group.Value){
            const auto Axis=Pose.GetRotation();
            const auto Half=Pose.GetScale3D().GetAbs()*50.;
            const auto Reach=Axis.GetAxisX().GetAbs()*Half.X+Axis.GetAxisY().GetAbs()*Half.Y+Axis.GetAxisZ().GetAbs()*Half.Z;
            Insert.Bounds+=Pose.GetLocation()-Reach;
            Insert.Bounds+=Pose.GetLocation()+Reach;
        }
    }
    const FVector Size=Insert.Bounds.GetSize();
    const double Depth=Dock>=0?12.:solartruck::DeviceDepth(Unit);
    const double Scale=std::min({1.,(Slot.W-2.)/Size.X,(Slot.L-2.)/Size.Y,Depth/Size.Z});
    const auto Foot=Insert.Bounds.GetCenter()-FVector(0.,0.,.5*Size.Z);
    for(const auto& Group:Insert.Parts){
        auto& Out=Queue.FindOrAdd(Group.Key);
        Out.Reserve(Out.Num()+Group.Value.Num());
        for(const auto& Pose:Group.Value)
            Out.Emplace(Rotation*Pose.GetRotation(),Base+Rotation.RotateVector((Pose.GetLocation()-Foot)*Scale),Pose.GetScale3D()*Scale);
    }
    return Size*Scale;
}

// The service hoist grips this carrier, leaving the two banks of loose
// DC plugs clear of its jaws. Reuse the same unmounted HMS as on delivery.
static constexpr double ReturnCarrierHalf=24.5, ReturnForkGap=2.6;
void ReturnMicro(const solar::Build& B,FVector Base)
{
    using namespace solarpaint;
    constexpr double Deck=ReturnForkGap+1.2;
    Part(Base+FVector(0.,0.,Deck-.6),{26.,ReturnCarrierHalf*2.,1.2},0x9d6d3e);
    for(double S:{-1.,1.}){
        Part(Base+FVector(0.,S*10.,ReturnForkGap*.5),{25.,3.,ReturnForkGap},Timber);
        Part(Base+FVector(0.,S*(ReturnCarrierHalf-.6),Deck+3.1),{26.,1.2,6.2},0xc6935e);
        Part(Base+FVector(S*12.45,0.,Deck+1.4),{1.1,46.6,2.8},0xe4ddca);
    }
    Part(Base+FVector(0.,0.,Deck+.23),{23.8,46.6,.46},0xe4ddca);
    PackedDevice(B,B.unit,{0.,0.,23.8,46.6},Base+FVector(0.,0.,Deck+.46),FQuat::Identity);
}

// OEM references: Stäubli 11014101 pp. 1–3 and MA273 p. 1.
// Supply::Connector contains two unassembled halves, not a harness.
// Local +X runs from the mating end towards the gland. +Y separates
// the two rows. Dimensions are centimetres before fitting the card.
void LooseMC4(bool Plug,bool Fine)
{
    using namespace solarpaint;
    constexpr int Resin=0x303238,Grip=0x42454a,Cap=0x24262b,Black=0x101217;
    constexpr double Back=1.3,Floor=.08,AxisZ=Floor+.94;
    const double Row=Plug?1.15:-1.15;
    const double Tip=Back-(Plug?7.14:6.71);
    auto Body=[&](double X,double Y,double Z,double L,double W,double H,int Tone){
        Part({X,Row+Y,AxisZ+Z},{L,W,H},Tone);
    };
    auto Round=[&](double A,double B,double D,int Tone){
        Beam({A,Row,AxisZ},{B,Row,AxisZ},D,Tone,true);
    };
    // Two flat spring arms flank the narrow KBT4 socket nose. The KST4
    // plug has a much broader shroud with an opening on either side.
    const double Neck=Tip+(Plug?1.25:2.26);
    if(!Plug){
        Round(Tip,Neck,.742,Resin);
        Round(Tip,Tip+.08,.78,Grip);
        Round(Tip-.001,Tip+.012,.57,Black);
        Round(Neck-.45,Neck,.89,Cap);
        Round(Neck-.29,Neck-.12,1.01,Black);
        for(double S:{-1.,1.}){
            Body(Neck-.46,S*.741,0.,.99,.129,.56,Cap);
            Body(Neck-.87,S*.829,0.,.21,.105,.55,Resin);
            const auto Angle=FQuat(FVector::UpVector,S*.31);
            Part({Neck-.965,Row+S*.77,AxisZ},{.36,.108,.54},Grip,Angle);
        }
    }else{
        Round(Tip+.08,Neck,.99,Cap);
        Round(Tip+.035,Tip+.092,1.25,Resin);
        Round(Tip+.027,Tip+.045,.99,Black);
        for(double S:{-1.,1.}){
            Body(Tip+.632,0.,S*.64,1.26,.78,.28,Resin);
            Body(Tip+.323,0.,S*.839,.65,.71,.13,Grip);
            for(double T:{-1.,1.})
                Body(Tip+.32,S*.64,T*.37,.64,.31,.33,Resin);
            if(Fine) Body(Tip+.316,S*.682,0.,.624,.13,.41,Black);
        }
    }
    Round(Neck,Back-2.8,1.69,Resin);
    Round(Neck,Neck+.095,1.88,Grip);
    Round(Back-3.18,Back-2.8,1.87,Cap);
    const double Mid=(Neck+Back-3.18)*.5;
    Body(Mid,0.,.823,Back-3.18-Neck,.47,.094,Cap);
    if(Fine){
        // Recessed paired grip pockets leave a raised centre spine.
        const int Windows=Plug?4:2;
        const double Step=(Back-3.28-Neck)/Windows;
        for(double S:{-1.,1.}){
            const auto Slope=FQuat(FVector::ForwardVector,-S*.72);
            for(int J=0;J<Windows;++J){
                const double X=Neck+.12+(J+.5)*Step;
                Part({X,Row+S*.557,AxisZ+.635},{Step*.78,.46,.082},Black,Slope);
                Part({X+.396*Step,Row+S*.557,AxisZ+.635},{.065,.54,.12},Grip,Slope);
            }
        }
        Body(Back-2.989,0.,.915,.201,.45,.041,Grip);
        if(!Plug){
            Body(Mid,0.,.889,.31,.065,.037,Grip);
            Body(Mid,0.,.889,.065,.31,.037,Grip);
        }
    }
    // A few exposed turns ahead of the straight-fluted compression nut.
    Round(Back-2.8,Back-2.18,1.37,Black);
    for(int K=0;K<3;++K)
        Round(Back-2.769+.19*K,Back-2.67+.19*K,1.57,Resin);
    Round(Back-2.2,Back-.77,1.74,Cap);
    Round(Back-2.2,Back-1.81,1.88,Resin);
    Round(Back-.81,Back-.56,1.65,Resin);
    Round(Back-.56,Back-.31,1.48,Cap);
    Round(Back-.31,Back,1.31,Resin);
    Round(Back-.014,Back+.001,.81,Black);
    const int Flutes=Fine?12:6;
    for(int K=0;K<Flutes;++K){
        const auto Twist=FQuat(FVector::ForwardVector,K*2.*UE_PI/Flutes);
        Part(FVector(Back-1.3,Row,AxisZ)+Twist.RotateVector({0.,0.,.896}),{1.04,.159,.087},Grip,Twist);
        if(Fine && !(K%2))
            Part(FVector(Back-.43,Row,AxisZ)+Twist.RotateVector({0.,0.,.727}),
                {.72,.143,.1},Resin,Twist*FQuat(FVector::RightVector,.22));
    }

    // Loose tin-plated copper contacts. The small pin and the larger
    // socket sleeve each have a retention collar and an open crimp barrel.
    constexpr double Rear=5.81,Z=Floor+.33;
    const double Nose=Rear-(Plug?3.76:3.26),Stop=Rear-(Plug?2.36:1.52);
    auto Tin=[&](double A,double B,double D,int Tone){
        Beam({A,Row,Z},{B,Row,Z},D,Tone,true);
    };
    Tin(Nose,Stop,Plug?.4:.55,Alloy);
    if(Plug) Tin(Nose,Nose+.087,.371,White);
    else{
        Tin(Nose-.002,Nose+.009,.4,Iron);
        if(Fine)for(double D:{.33,1.23})
            Part({Nose+D,Row,Z+.269},{.15,.095,.03},Iron);
    }
    Tin(Stop,Stop+.38,.63,Zinc);
    Tin(Stop+.38,Rear-.5,.49,Alloy);
    Tin(Rear-.99,Rear-.89,.55,Zinc);
    if(Fine)for(double S:{-1.,1.})
        Part({Stop+.19,Row+S*.277,Z},{.34,.067,.21},Alloy,FQuat(FVector::UpVector,-S*.117));
    Part({Rear-.26,Row,Floor+.046},{.52,.598,.092},Zinc);
    for(double S:{-1.,1.})
        Part({Rear-.26,Row+S*.265,Floor+.306},{.52,.083,.604},Alloy);
    if(Fine) for(int I=0;I<3;++I)
        Part({Rear-.104-I*.132,Row,Floor+.103},{.054,.482,.028},Alloy);
}

void PackedConnectors(FVector Base,FQuat Rotation,double Width,double Length,int Pairs)
{
    const auto Layout=solartruck::ConnectorLayout(Width,Length,Pairs);
    const auto Q=Rotation*FQuat(FVector::UpVector,.5*UE_PI);
    static TMap<int32,TArray<FTransform>> Stamp[2];
    for(int I=0;I<Pairs;++I){
        // Keep the inspected sample detailed. Additional trays use
        // fewer moulding ridges for large orders. Always keep both pins.
        const bool Fine=I==0 || Pairs<=6;
        auto& Parts=Stamp[int(Fine)];
        if(!Parts.Num()){
            Swap(Queue,Parts);
            Part({0.,0.,.04},{12.08,4.82,.08},0xf3f2ea);
            Part({0.,0.,.094},{11.89,.058,.028},0xc5c6bf);
            for(bool Plug:{false,true}) LooseMC4(Plug,Fine);
            Swap(Queue,Parts);
        }
        const auto Center=Base+Q.RotateVector({Layout.X(I,Pairs),Layout.Y(I),0.});
        for(const auto& Group:Parts){
            auto& Out=Queue.FindOrAdd(Group.Key);
            Out.Reserve(Out.Num()+Group.Value.Num());
            for(const auto& Pose:Group.Value)
                Out.Emplace(Q*Pose.GetRotation(),Center+Q.RotateVector(Pose.GetLocation()*Layout.Scale),
                    Pose.GetScale3D()*Layout.Scale);
        }
    }
}

// The two- and three-way adapters use the installed Y mouldings.
void PackedBranches(FVector Base,FQuat Rotation,double Width,double Length,int Ways,int Pairs)
{
    if(Pairs<=0) return;
    const double Pitch=Ways==2?7.2:8.95;
    constexpr double Span=21.85;
    solartruck::Tray Grid{};
    int Columns=1;
    bool Turn=false;
    double Scale=0.;
    for(bool Flipped:{false,true}){
        const double A=(Flipped?Length:Width)-1.,D=(Flipped?Width:Length)-1.;
        for(int C=1;C<=Pairs;++C){
            const int Rows=(Pairs+C-1)/C;
            const double Fit=std::min({1.,A/(Span*Rows),D/(2.*Pitch*C)});
            if(Fit<=Scale) continue;
            Grid={0.,0.,A,D};
            Scale=Fit;
            Turn=Flipped;
            Columns=C;
        }
    }
    if(Scale<=0.) return;
    const auto TrayRot=Turn?Rotation*FQuat(FVector::UpVector,.5*UE_PI):Rotation;
    const auto HeadRot=TrayRot*FQuat(FVector::UpVector,.5*UE_PI)*FQuat(FVector::ForwardVector,.5*UE_PI);
    for(int I=0;I<Pairs;++I){
        const auto Cell=Grid.Grid(I,Pairs,Columns);
        for(int Sign:{-1,1}){
            const auto Center=Base+TrayRot.RotateVector({Cell.A,Cell.D+Sign*Pitch*.5*Scale,
                (Ways==2?1.13:1.45)*Scale});
            YConnector(Center-TrayRot.RotateVector({1.16*Scale,0.,0.}),HeadRot,Ways,Sign,Scale);
        }
    }
}

#include "SolarMeterFaces.inl"

// Front-facing millimetre dimensions converted to the tray's centimetres.
// The rear DIN channel is recessed. Both shoulders rest on the insert.
// AE1X0311 (Anker DE, three-phase) and DTSU666-H (Huawei EU, 100 A).
void MeterAssembly(FVector Foot,FQuat Rotation,bool Gen2,bool Installed=false,bool Powered=false)
{
    using namespace solarpaint;
    constexpr int Shell=0x32353a,Cap=0x24262b,Black=0x101217,Signal=0x189fcf;
    auto At=[&](double X,double Y,double Z){return Foot+Rotation.RotateVector({Y,X,Z});};
    auto Mold=[&](double X,double Y,double Start,double W,double H,double D,int Tone){
        Part(At(X,Y,Start+D*.5),{H,W,D},Tone,Rotation);
    };
    auto Lens=[&](double X,double Y,double Start,double Diameter,double D,int Tone){
        Part(At(X,Y,Start+D*.5),{Diameter,Diameter,D},Tone,Rotation,1);
    };
    auto Legend=[&](const char* Word,double X,double Y,double Z,double Size,int Tone){
        auto Plane=[&](double U,double V,double T){return At(X+V,Y+T,Z-U);};
        DeviceLettering(Plane,Word,0.,0.,0.,Size,0.,Tone);
    };
    const double Width=Gen2?1.866:7.2,Height=Gen2?10.5:10.;
    const int Housing=Gen2?Shell:White;
    for(int S:{-1,1})
        Mold(0.,S*(Height+3.5)*.25,0.,Width,(Height-3.5)*.5,.7,Housing);
    if(Gen2){
        // No LCD. The middle nose carries a dark fascia, three unlit
        // status lenses and one round button. A brass antenna boss sits below.
        // The small terminal reliefs stay inside the 105 mm rail envelope.
        Mold(0.,0.,.7,Width,10.43,3.8,Shell);
        Mold(0.,0.,4.5,Width,10.37,.16,Cap);
        for(int S:{-1,1}){
            Mold(0.,S*3.59,4.66,1.61,2.77,.04,Shell);
            Mold(S*.884,0.,4.66,.08,10.18,.08,Iron);
        }
        Mold(0.,0.,4.66,1.9,4.31,1.57,Shell);
        for(double K:{-1.,1.})Mold(.852*K,-3.93,4.66,.155,2.63,.69,Shell);
        Mold(0.,-.23,6.23,1.72,3.79,.21,Cap);
        Mold(0.,-.29,6.44,1.51,3.58,.08,Black);
        Mold(0.,-.28,6.52,1.33,3.33,.025,Graphite);
        Legend("ANKER",0.,1.08,6.56,.237,White);
        Legend("SOLIX",0.,.77,6.56,.175,Alloy);
        for(int I=0;I<3;++I){
            const double Y=.19-I*.435;
            Mold(.274,Y,6.545,.209,.209,.022,Iron);
            Mold(.274,Y,6.567,.15,.15,.017,Powered?0x5bcaff:0x304355);
        }
        Lens(-.18,.19,6.545,.22,.022,Alloy);
        Lens(-.18,.19,6.567,.16,.012,Graphite);
        Mold(-.18,.284,6.58,.037,.139,.014,Alloy);
        Mold(-.18,-.245,6.545,.043,.184,.023,Alloy);
        for(double K:{-1.,1.})for(double J:{-1.,1.})
            Beam(At(-.18+.13*K,-.245,6.562),At(-.18+.086*K,-.245+.094*J,6.562),.035,Alloy);
        Legend("485",-.18,-.68,6.56,.163,Alloy);
        Lens(0.,-1.3,6.545,.63,.035,Iron);
        Lens(0.,-1.3,6.58,.57,.047,Black);
        Lens(0.,-1.3,6.627,.25,.043,Shell);
        Lens(0.,-3.15,4.7,.51,.048,Black);
        Lens(0.,-3.15,4.748,.435,.076,0xc79946);
        Lens(0.,-3.15,4.824,.149,.025,Black);
        // AE1X0311 three-phase overview, p.3. Top, from the rear:
        // CT (PV/ESS), CT (GRID), RS485 A/B. Bottom: L1 L2 L3 N.
        for(double Z:{1.12,2.54}){
            Mold(0.,5.214,Z-.602,1.34,.026,1.204,Iron);
            Mold(0.,5.219,Z-.56,1.24,.035,1.12,Black);
            Mold(0.,5.24,Z-.57,.49,.015,.106,Iron);
            for(double K:{-1.,1.})for(int J=-1;J<=1;++J)
                Mold(J*.33,5.239,Z+K*.22-.048,.092,.012,.096,Alloy);
        }
        // Side key on the broad right cheek, three-phase drawing p.3.
        auto Key=[&](const char* Text,double Y,double Z,double Size){
            auto Plane=[&](double U,double V,double T){return At(.936+U,Y+T,Z-V);};
            DeviceLettering(Plane,Text,0.,0.,0.,Size,0.,Alloy);
        };
        Key("CT PV/ESS",4.43,1.12,.148);
        Key("CT GRID",4.43,2.54,.168);
        Key("RS485",4.43,3.79,.168);
        Key("A  B",4.85,3.79,.172);
        Key("AC INPUT",-4.19,2.21,.163);
        Mold(0.,5.22,3.38,1.18,.032,.82,Iron);
        for(double K:{-1.,1.}){
            Mold(0.,5.238,3.79+K*.19-.14,.78,.013,.28,Black);
            Mold(-.442,5.237,3.79+K*.19-.14,.221,.022,.28,0x428d34);
        }
        for(int I=0;I<4;++I){
            const double Z=I==0?1.12:I==1?2.54:I==2?3.79:2.21;
            const double D=I<2?1.18:I==2?.93:2.88;
            const double Y=I==3?-4.65:4.85,H=I==3?.6:.47;
            for(double K:{-1.,1.}){
                Mold(.934,Y+K*H*.5,Z-D*.5,.008,.022,D,Iron);
                Mold(.934,Y,Z+K*D*.5,.008,H,.022,Iron);
                if(I<2)for(int J=-1;J<=1;++J)Mold(.934,Y+.097*K,Z+.235*J,.008,.054,.048,Iron);
            }
        }
        Mold(0.,-5.211,.73,1.18,.036,2.96,Iron);
        for(int J=0;J<4;++J){
            const double Z=1.13+.72*J;
            Mold(0.,-5.231,Z-.29,.86,.021,.58,Black);
            Mold(0.,-5.243,Z-.083,.38,.012,.166,0xb89758);
            Key(J==0?"N":J==1?"L3":J==2?"L2":"L1",-4.65,Z,.202);
        }
    }else{
        // https://solar.huawei.com/dam/asset/view/1f277281dfcc49658a6912d5abe6c78a.png
        // DTSU666-H 100 A. Retain the closed guards and their two inset steps.
        Mold(0.,0.,.7,7.2,10.,3.12,0xd3d5d4);
        for(int S:{-1,1}){
            Mold(0.,S*3.66,3.82,7.18,2.63,.69,White);
            Mold(0.,S*3.54,4.51,4.51,1.56,.09,0xeeeeea);
            Mold(0.,S*2.52,4.51,4.47,.36,.15,White);
            for(double J:{-1.,1.}){
                Mold(J*2.895,S*3.65,4.51,1.28,2.62,.09,0xeeeeea);
                Mold(J*2.89,S*4.63,4.6,.24,.21,.025,Graphite);
            }
        }
        Mold(0.,0.,3.82,7.16,4.72,2.28,White);
        Mold(0.,0.,6.1,7.04,4.57,.14,0xc8cdcd);
        Mold(0.,0.,6.24,6.91,4.42,.075,0xf1f0eb);
        Mold(0.,1.91,6.315,6.66,.29,.025,Signal);
        Mold(-2.61,1.64,6.315,1.43,.25,.025,Signal);
        Legend("DTSU666-H",-2.58,1.81,6.347,.177,White);
        Legend("SMART POWER SENSOR",1.67,1.32,6.337,.166,Dark);
        Mold(.49,.26,6.315,4.88,1.63,.085,Graphite);
        Mold(.49,.26,6.4,4.79,1.54,.04,Powered?0x9acdfa:0x48503b);
        Mold(-1.14,-1.43,6.315,.21,.21,.043,Signal);
        Mold(-1.14,-1.43,6.358,.12,.12,.014,Powered?0x5bcaff:Graphite);
        for(double K:{-1.,1.}){
            Mold(-1.14+.055*K,-1.13,6.315,.026,.13,.017,Dark);
            Mold(-1.14+.104*K,-1.19,6.315,.11,.025,.017,Dark);
        }
        Mold(-1.14,-1.08,6.315,.13,.025,.017,Dark);
        Legend("100A/40mA",-2.69,.26,6.333,.138,Dark);
        Legend("50/60Hz",-2.69,-.29,6.333,.138,Dark);
        for(int I=0;I<3;++I){
            const double X=-.21+I*1.22;
            Mold(X,-1.27,6.315,.99,.73,.085,Iron);
            Mold(X,-1.27,6.4,.89,.64,.111,Signal);
            if(I<2) Legend(I==0?"SET":"ESC",X,-1.27,6.523,.186,White);
            else{
                Mold(X,-1.27,6.511,.36,.068,.021,White);
                for(double K:{-1.,1.})
                    Beam(At(X+.17,-1.27,6.52),At(X+.06,-1.27+.11*K,6.52),.06,White);
            }
        }
    }
    if(Installed) return;

    // One triple CT loom for the SOLIX. The sensor kit on the Huawei
    // has larger clamps and a separate communications lead.
    const double Radius=Gen2?2.14:4.29,LeadX=Gen2?-4.02:-10.2;
    const double Gauge=Gen2?.64:1.46;
    auto Loop=[&](int K){
        const double Angle=K*(UE_PI/9.);
        return At(LeadX+Radius*FMath::Sin(Angle),Radius*FMath::Cos(Angle),Gauge*.5);
    };
    for(int I=0;I<18;++I) Beam(Loop(I),Loop(I+1),Gauge,Rubber,true);
    for(int S:{-1,1}) Mold(LeadX+S*Radius,0.,0.,Gauge+.19,.56,Gauge+.12,White);
    if(Gen2){
        // Rod antenna with its adhesive foot, coax and a loose brass plug.
        Beam(At(-7.74,-3.29,1.08),At(-7.74,4.59,1.08),.53,Cap,true);
        Beam(At(-7.74,-4.18,1.08),At(-7.74,-2.61,1.08),1.01,Shell,true);
        Beam(At(-7.74,-4.69,1.08),At(-7.74,-4.06,1.08),2.16,Cap,true);
        Mold(-7.74,3.54,0.,.96,.52,.86,White);
        Beam(At(-6.73,-4.33,.68),At(-5.65,-4.23,.14),.28,Rubber,true);
        Beam(At(-5.65,-4.23,.14),At(-4.02,-2.14,.32),.28,Rubber,true);
        Beam(At(-4.02,2.14,.32),At(-3.17,3.95,.21),.28,Rubber,true);
        Beam(At(-3.17,3.95,.21),At(-2.3,4.31,.21),.41,0xc79946,true);
    }else Mold(LeadX,-4.37,0.,1.1,1.72,1.65,White);
    const double Mid=Gen2?4.05:8.4,P=Gen2?3.5:4.1,H=Gen2?1.94:2.46;
    const double Side=Gen2?1.16:1.76,Gap=Gen2?.54:.76;
    for(int I=-1;I<=1;++I){
        const double Y=I*P;
        for(int S:{-1,1}){
            Mold(Mid,Y+S*(Gap+.49),0.,2.*Side+.95,.98,H,Cap);
            Mold(Mid+S*Side,Y,0.,.96,2.*Gap,H,Shell);
        }
        Mold(Mid-Side,Y,H,.62,1.71,.075,White);
        Mold(Mid+Side,Y,H,.42,1.07,.087,Iron);
        const double Tip=Mid+Side+.44;
        if(Gen2){
            Beam(At(Tip,Y,.14),At(6.31,Y,.14),.27,Rubber,true);
            if(I) Beam(At(6.31,Y,.14),At(6.31,0.,.14),.27,Rubber,true);
            continue;
        }
        Mold(Tip+1.24,Y,0.,2.52,.55,.64,Rubber);
        Mold(Tip+2.18,Y,0.,.64,.98,.85,Cap);
    }
    if(Gen2){
        Mold(6.72,0.,0.,1.02,1.12,.91,Shell);
        Beam(At(7.21,0.,.21),At(7.94,0.,.21),.41,Rubber,true);
        Beam(At(7.94,0.,.21),At(7.94,-2.82,.21),.41,Rubber,true);
        Mold(7.94,-3.51,0.,1.05,1.43,.97,Cap);
        Mold(7.94,-3.38,.97,.56,.58,.1,Iron);
    }
}

// Loose accessories are part of the inspection insert, never the installed
// face. Count supplied transformers, not the sockets on the meter.
void PackedMeterSet(FVector Foot,FQuat Rotation,solar::meterchoice::Id Model,double W,double L)
{
    using M=solar::meterchoice::Id;
    using namespace solarpaint;
    const double Height=Model==M::HitKit?10.84:10.;
    const double BodyScale=std::min({1.,(W-.72)/Height,(L-.72)/7.2});
    // Explicit kit list. A future reader or a direct meter gets no loose CT.
    double Width=0.;
    switch(Model){
        // HIT-(5–20)L-G3 manual p.20, QIG p.43. The optional second
        // three-phase loom is not in the standard Meter-1T-G3 box.
        case M::HitKit:Width=1.8;break;
        case M::HoyCT:case M::ShellyPro:case M::Shelly400:case M::Shelly63:
        case M::Shelly50:case M::EcoShelly:Width=1.9;break;
        case M::EcoDual:Width=2.;break;
        case M::Shelly:Width=2.2;break;
        case M::Solix:Width=3.5;break;
        case M::Eco:Width=3.6;break;
        case M::ZenCT:Width=3.65;break;
        // SmartPS-250A-T0, all three suppliers in Huawei's change notice.
        case M::Yds:case M::Dtsu71:case M::Dhsu:Width=7.2;break;
        default:MeterFace(Foot,Rotation,Model,false,BodyScale);return;
    }
    // In the inspection view W runs up the screen. Keep the case at
    // its original scale, allowing for the shorter dock and HMS trays.
    const bool Double=Model==M::EcoDual,Bar=Model==M::Shelly63;
    const bool Wide=Model==M::Yds || Model==M::Dtsu71 || Model==M::Dhsu;
    const bool Harness=Model==M::HitKit || Model==M::Solix || Model==M::Eco || Model==M::HoyCT || Double;
    const int Count=Model==M::Shelly50?2:3;
    const double Radius=Bar?.55:Model==M::Shelly50?.61:Wide || Model==M::Shelly400?1.:.80;
    const double Span=Bar?1.8:Model==M::Solix?5.:2.*Radius+1.30;
    const double Pitch=Bar?1.8:Span+1.10;
    const double Length=Bar?3.15:Model==M::Solix?5.:3.35+2.*Radius;
    const double Depth=Bar?1.64:Model==M::Solix?3.:Model==M::Shelly50?2.36:3.15;
    const double Run=Length+5.20;
    // The HMeter ships with a separate antenna. The A17X7 and the two
    // EcoFlow kits also include a cabled antenna, beyond any short stub.
    const bool Rod=Model==M::HoyCT;
    const double Aerial=Rod?1.65:Model==M::Solix || Model==M::Eco || Double?3.9:0.;
    const double Space=std::min(L,W*1.52)-.72;
    const double Scale=std::min({1.,(W-.72)/(Count*Pitch),(Space-Width*BodyScale)/(Aerial+(Double?2.*Run:Run))});
    const double BodyX=.5*(Aerial-(Double?0.:Run))*Scale;
    MeterFace(Foot+Rotation.RotateVector({0.,BodyX,0.}),Rotation,Model,false,BodyScale);
    if(Aerial>0.){
        const double Edge=BodyX-Width*BodyScale*.5-(Double?Run:0.)*Scale;
        const auto Point=[&](double X,double Y,double Z){
            return Foot+Rotation.RotateVector({Y*Scale,Edge-X*Scale,Z*Scale});
        };
        const double Axis=Rod?.85:1.16,Z=Rod?.44:.91;
        Beam(Point(Axis,-3.76,Z),Point(Axis,4.35,Z),.54*Scale,Graphite,true);
        Beam(Point(Axis,-4.18,Z),Point(Axis,-3.16,Z),.88*Scale,Iron,true);
        if(Rod)Beam(Point(Axis,-4.53,Z),Point(Axis,-4.11,Z),.52*Scale,0xb99453,true);
        else{
            Beam(Point(Axis,-4.78,Z),Point(Axis,-4.08,Z),1.82*Scale,Graphite,true);
            Beam(Point(Axis,-4.34,Z),Point(3.43,-3.67,.16),.25*Scale,Rubber,true);
            Beam(Point(3.43,-3.67,.16),Point(3.43,3.8,.16),.25*Scale,Rubber,true);
            Beam(Point(3.43,3.8,.16),Point(2.58,3.8,.16),.25*Scale,Rubber,true);
            Beam(Point(2.58,3.8,.16),Point(2.58,-2.36,.16),.25*Scale,Rubber,true);
            Beam(Point(2.58,-2.36,.16),Point(2.58,-3.05,.16),.32*Scale,0xb99453,true);
            Part(Point(3.,.13,.19),{.51*Scale,1.30*Scale,.38*Scale},White,Rotation);
        }
    }
    for(int Bundle=0;Bundle<(Double?2:1);++Bundle){
        const double Sign=Bundle?-1.:1.;
        const double Start=BodyX+Sign*(Width*BodyScale*.5+.60*Scale);
        auto At=[&](double X,double Y,double Z){
            return Foot+Rotation.RotateVector({Y*Scale,Start+Sign*X*Scale,Z*Scale});
        };
        auto Block=[&](double X,double Y,double Z,double A,double B,double C,int Tone){
            Part(At(X,Y,Z+C*.5),{B*Scale,A*Scale,C*Scale},Tone,Rotation);
        };
        constexpr int Lid=0x383c40,Body=0x202428;
        const double Hub=Length+.63;
        for(int I=0;I<Count;++I){
            const double Y=(I-(Count-1)*.5)*Pitch;
            // Meter-G3 Fig. 2-2: 49.5 x 29 mm body, 37 mm across
            // hinge and latch, 16 mm clear bore on the standard 120 A CT.
            const double Centre=Bar?Length*.5:Radius+1.;
            const double Rear=Centre+Radius;
            Block((Centre-Radius)*.5,Y,0.,Centre-Radius,Span,Depth,Lid);
            Block((Length+Rear)*.5,Y,0.,Length-Rear,Span,Depth,Body);
            for(double K:{-1.,1.}){
                Block(Centre,Y+K*(Span*.5+Radius)*.5,0.,2.*Radius,Span*.5-Radius,Depth,Lid);
                // Four chamfers leave real through holes, including
                // the three adjacent apertures in the Shelly 3CT63 bar.
                for(double J:{-1.,1.}){
                    const double D=.82*Radius;
                    Part(At(Centre+J*Radius,Y+K*Radius,Depth*.5),
                         {D*Scale,D*Scale,Depth*Scale},Iron,Rotation*FQuat(FVector::UpVector,UE_PI*.25));
                }
            }
            if(Bar)continue;
            Block(Rear-.26,Y-Span*.5-.19,0.,.74,.42,Depth*.71,Body);
            Block(Rear-.26,Y+Span*.5+.19,0.,.92,.42,Depth*.79,Lid);
            Block(Length-.90,Y,Depth,.86,Span*.56,.045,White);
            for(double K:{-1.,1.})
                Beam(At(Length-1.10,Y+.35*K,Depth+.055),At(Length-.72,Y,Depth+.055),.095*Scale,Iron);
            Block(Length+.12,Y,.23,.26,.43,.43,Rubber);
            Beam(At(Length+.22,Y,.44),At(Hub,Y,.32),.235*Scale,Rubber,true);
            if(Y!=0.)Beam(At(Hub,Y,.32),At(Hub,0.,.32),.235*Scale,Rubber,true);
        }
        // One three-aperture transformer, not three separate clamps.
        if(Bar){
            Block(Length+.10,0.,0.,.20,Pitch*Count,Depth,Body);
            Beam(At(Length+.18,0.,.32),At(Hub,0.,.32),.32*Scale,Rubber,true);
        }
        // Fold the unconnected leads alongside the clamps. The Dual CT
        // meter ships with two independent three-phase cables.
        const double CX=Length+2.67;
        auto Coil=[&](int I){
            const double A=I*(UE_PI/10.);
            return At(CX+1.34*FMath::Cos(A),3.12*FMath::Sin(A),.32);
        };
        Beam(At(Hub,0.,.32),Coil(10),.41*Scale,Rubber,true);
        for(int I=0;I<20;++I)Beam(Coil(I),Coil(I+1),.64*Scale,Rubber,true);
        for(double K:{-1.,1.})Block(CX+K*1.34,.0,0.,.76,.46,.74,White);
        if(Harness){
            Beam(Coil(15),At(CX,-4.04,.32),.33*Scale,Rubber,true);
            Block(CX,-4.42,0.,1.02,.91,.72,Lid);
            Block(CX,-4.47,.72,.56,.52,.09,Iron);
        }else{
            for(int I=0;I<Count;++I){
                const double X=CX+(I-(Count-1)*.5)*.98;
                Beam(Coil(15),At(X,-4.02,.32),.18*Scale,Rubber,true);
                if(Wide){
                    for(double K:{-1.,1.})Beam(At(X,-4.02,.32),At(X+K*.22,-4.76,.22),.14*Scale,K<0.?White:0x235594,true);
                }else Block(X,-4.30,0.,.73,.78,.62,Body);
            }
        }
    }
}

// Local centimetres. The truck follows the original road at X = -1230.
// Delivery is non-interactive scenery, never a freight or lifting prescription.
void Freight(const solar::Build& B,const solar::Order& Bill,double T,double Open,const solar::UpgradeOffer* StorageOrder=nullptr)
{
    using namespace solarpaint;
    constexpr int Paint=0xf2f2ef, Trim=0x51616a, Ink=0x121820, Paper=0xc6935e, Edge=0x9a6f42, HiViz=0xfca31b, Red=0xac2415;
    auto Ease=[](double A,double L,double H){
        const double U=FMath::Clamp((A-L)/(H-L),0.,1.);return U*U*(3.-2.*U);
    };
    const bool PanelOrder=StorageOrder && StorageOrder->addPanel();
    const auto StopPoint=StorageOrder?solartruck::UpgradeLanding(B,PanelOrder):solartruck::Landing{};
    if(StorageOrder && StopPoint.pickup)
    {
        PickupOrder(B,*StorageOrder,StopPoint);
        return;
    }
    const double X=StopPoint.TruckX,Y=solartruck::TruckY(T,StopPoint),Drive=Y+1458.;
    const double DoorDown=Ease(T,.222,.315),Drop=Ease(T,.505,.637);
    const double Floor=solartruck::DeckHeight(T),Pitch=(1.-DoorDown)*.5*PI;
    const double Steps=solartruck::Phase(T);
    const auto Track=solartruck::Route(Steps,Y,StopPoint);
    const auto Up=FVector::UpVector;
    auto V=[&](double A,double D,double C){return FVector(X+A,Y+D,C);};
    auto Cb=[&](double A,double D,double C,double W,double L,double H,int Color){
        Part(V(A,D,C),FVector(W,L,H),Color);
    };
    // TruckY has reached its stop at .22. The only other moving parts in
    // this prefix are the lift cylinders. Leave them fully animated during
    // descent and build a fresh prefix on the first frame at street level.
    const bool Stream=!StorageOrder && ASolarSet::StreamFreight();
    const bool Parked=Stream && T>=.22 && (T<=.505 || T>=.637);
    auto Chassis=[&](){
    if(Parked && Set.ParkedFloor==Floor && !Set.ParkedPrefix.IsEmpty())
    {
        for(const auto& Prefix:Set.ParkedPrefix)
        {
            const auto& Prior=Set.PreviousPoses.FindChecked(Prefix.Key);
            Queue.FindOrAdd(Prefix.Key).Append(Prior.GetData(),Prefix.Value);
        }
        ReusedTruck=true;
        return;
    }
    Set.ParkedFloor=-1.;
    Cb(0,359,78,158,676,28,Ink);
    Cb(0,265,105,243,530,23,Trim);
    Cb(0,266,114,234,530,6,0x806c59);
    // Narrow steel sill bridges the gap between the cargo floor and
    // the fully raised platform for the jack's small load rollers.
    Cb(0.,-1.92,116.6,220.,6.,.8,Iron);
    Cb(0.,-1.92,114.,142.,5.9,4.4,Trim);
    Cb(0,534,235,244,10,261,Paint);
    Cb(0,267,367,246,538,9,Paint);
    Cb(0,620,148,230,167,100,Paint);
    Cb(0,705,143,199,8,90,Paint);
    Cb(0,617,236,214,154,90,Glass);
    // Raked windscreen, rounded nose posts and a roof fairing. Keep the
    // front profile below the cargo body rather than stacking roof boxes.
    const FQuat Rake(FVector::ForwardVector,.165);
    Part(V(0,702,237),{199.,7.,91.},Rubber,Rake);
    Part(V(0,705,237),{193.,3.,82.},Glass,Rake);
    Cb(0,712,191,191,7,8,Ink);
    Cb(0,612,288,228,176,15,Paint);
    Cb(0,611,279,226,176,5,Ink);
    Cb(0,617,295,219,159,9,Paint);
    const FQuat Fairing(FVector::ForwardVector,-.342);
    Part(V(0,617,327),{221.,170.,9.},Paint,Fairing);
    for(int I=0;I<12;++I){
        const double H=55.-I*4.58;
        Cb(0.,546.+I*13.,298.+H*.5,218.,13.,H,Paint);
    }
    Cb(0,711,94,232,13,39,Trim);
    Cb(0,713,76,230,12,7,Ink);
    Cb(0,718,94,131,4,26,Ink);
    Cb(0,721,93,52,2,11,White);
    Cb(23.,722.,93.,5.,1.,11.,Blue);
    Cb(0,711,146,139,7,68,Ink);
    Cb(0,715,174,137,2,4,Alloy);
    for(int I=0;I<6;I++) Cb(0,715,120+I*9,129+I,4,2.4,I==5?Alloy:Trim);
    for(int I=-4;I<=4;++I) Cb(I*14.,713.6,142.,1.4,2.,53.,Iron);
    Cb(0,717,155,33,1.3,12,Ink);
    Cb(0,718,155,24,1.2,2.5,Alloy);
    for(int S:{-1,1})
    {
        Cb(120*S,264,238,6,533,251,Paint);
        Cb(124*S,268,168,2,530,49,Blue);
        Cb(124*S,268,199,2,530,7,0x4abcb1);
        for(double K:{0.,530.}) Cb(121*S,K,237,10,11,266,Alloy);
        for(double K:{116.,359.}) Cb(121*S,266,K,10,533,7,Alloy);
        for(int I=1;I<13;I++) Cb(125*S,I*41,123,1,1.1,1.1,Dark);
        for(double D:{89.,177.,265.,353.,441.}){
            Cb(123.25*S,D,278.,.68,1.1,152.,0xd5dad9);
            Cb(123.25*S,D,134.,.68,1.1,19.,0xd5dad9);
        }
        for(double D:{24.,507.})Cb(125.*S,D,352.,3.,15.,4.,Gold);
        Cb(108*S,554,237,14,33,86,Paint);
        Cb(111*S,573,237,7,5,82,Ink);
        Part(V(105*S,699,237),{14.,15.,89.},Paint,Rake);
        Part(V(108*S,702,147),{19.,7.,96.},Paint,FQuat(Up,S*-.39));
        Cb(115*S,602,169,4,22,9,Ink);
        Cb(118*S,602,171,3,19,3,Iron);
        Cb(115.6*S,685,154,1.7,1.3,87,Trim);
        Cb(115.6*S,573,153,1.7,1.4,89,Trim);
        Cb(116*S,631,199,2,117,4,Ink);
        Cb(109*S,660,237,5,4,76,Ink);
        Cb(116*S,671,146,3,16,6,Gold);
        Cb(115*S,677,82,5,44,44,Ink);
        for(int Step=0;Step<2;Step++){
            Cb(112*S,680,57+22*Step,19,45,5,Zinc);
            Cb(115*S,680,60+22*Step,13,42,1.6,Ink);
        }
        // A small sun-and-cell mark remains legible from across the road.
        for(int J=-2;J<=2;++J)for(int K:{-1,1})
            Cb(125.8*S,269.+11.*J+K*1.6,167.+K*5.2,1.5,9.3,8.7,White);
        Beam(V(124.7*S,300.,175.),V(126.9*S,300.,175.),16.,Gold,true);
        Cb(126.*S,270.,152.,1.6,57.,2.7,0x82c4c6);
        Cb(90*S,711,130,38,10,27,Ink);
        Cb(89*S,716,128,34,2,15,0xe2dfb6);
        Cb(89*S,717,137,33,2,2,White);
        Cb(105*S,717,131,5,2,16,Gold);
        Cb(88*S,718,95,24,2,9,Ink);
        Cb(88*S,719,95,17,2,5,Alloy);
        Cb(90*S,701,286,15,3,5,0xe2dfb6);
        Beam(V(73*S,716,192),V(49*S,712,204),2.6,Ink,true);
        Beam(V(83*S,712,204),V(12*S,712,204),1.9,Ink,true);
        Beam(V(108*S,677,265),V(137*S,673,267),4,Trim,true);
        Beam(V(114*S,680,200),V(137*S,673,211),4,Trim,true);
        Cb(138*S,672,240,10,17,60,Ink);
        Cb(138*S,663,248,8,2,35,Alloy);
        Cb(138*S,663,220,8,2,13,Iron);
        // Underbody tank straps, a separate utility locker and side guards.
        Cb(98*S,428,65,34,129,55,Iron);
        for(double K:{384.,468.})Cb(115*S,K,65,4,10,56,Ink);
        Cb(99*S,275,68,37,110,56,Trim);
        Cb(118*S,275,68,2,106,52,Iron);
        Cb(119*S,275,82,3,16,7,Ink);
        for(double K:{52.,79.})Cb(121*S,364,K,5,305,7,Alloy);
        for(double K:{221.,344.,505.})Cb(116*S,K,71,6,7,48,Dark);
        Cb(106*S,3,87,28,21,21,Ink);
        Cb(106*S,-8,87,26,2,14,Red);
        for(int I=0;I<6;I++) Cb(125*S,17+93*I,120,2,17,4,Gold);
        // Rounded tire shoulders, inset steel rims, cooling slots and rotating lug ring.
        for(double Ax:{140.,605.})
        {
            auto Disk=[&](double A,double L,double D,int Tone){
                Beam(V(S*A,Ax,46.),V(S*(A+L),Ax,46.),D,Tone,true);
            };
            Disk(79.,34.,91.,Ink);
            Disk(112.,3.,88.,Ink);
            Disk(114.,2.,82.,0x1e2326);
            Disk(115.,1.4,68.,Ink);
            Disk(116.,1.5,58.,Alloy);
            Disk(117.,1.,53.,Iron);
            Disk(117.6,1.,48.,Zinc);
            Disk(118.,2.,34.,Alloy);
            Disk(120.,2.,18.,Trim);
            Disk(122.,.6,13.,Zinc);
            for(int I=0;I<10;I++){
                const double A=Drive/45.5+PI*.2*I;
                const double U=FMath::Sin(A),W=FMath::Cos(A);
                auto Bolt=[&](double Rad,double At,double D,int Tone){
                    Beam(V(S*(At-1.),Ax+U*Rad,46.+W*Rad),V(S*At,Ax+U*Rad,46.+W*Rad),D,Tone,true);
                };
                Bolt(20.3,119.,5.3,Ink);
                Bolt(12.8,120.8,4.2,Iron);
                Bolt(12.8,121.6,2.4,Zinc);
            }
            Cb(98*S,Ax-50.,39.,34.,3.,55.,Ink);
            Cb(98*S,Ax-51.7,18.,31.,.5,3.,White);
            for(int J=-4;J<=4;++J){
                const double A=J*.302;
                Part(V(120.*S,Ax+49.6*FMath::Sin(A),46.+49.6*FMath::Cos(A)),
                    {6.,15.4,4.7},Ink,FQuat(FVector::ForwardVector,-A));
            }
        }
        Cb(S*115,-9.,87.,7.,1.5,11.,Gold);
        Cb(S*96,-9.,87.,5.,1.5,11.,White);
        for(double Z:{152.,227.,305.}){
            Cb(S*116.,254.,Z,2.,497.,8.,Zinc);
            Cb(S*114.5,254.,Z,1.,479.,2.8,Dark);
        }
        // Hydraulic cylinders and pins follow the OUTSIDE of the platform hinge.
        const auto Pin=V(S*84.,-10.,Floor-2.9),Ram=V(S*84.,65.,57.);
        Beam(Ram,Pin,4.6,Alloy,true);
        Beam(Ram,FMath::Lerp(Ram,Pin,.61),8.,Iron,true);
        Beam(Pin-FVector(7.,0.,0.),Pin+FVector(7.,0.,0.),5.9,Trim,true);
        Cb(S*79.,65.,60.,15.,17.,21.,Trim);
        Beam(V(S*79.,65.,57.),V(S*89.,65.,57.),10.,Ink,true);
        Beam(V(S*89.,65.,57.),V(S*90.,65.,57.),6.,Alloy,true);
    }
    if(Parked)
    {
        Set.ParkedFloor=Floor;
        Set.ParkedPrefix.Reset();
        for(const auto& Pair:Queue)
            if(!Pair.Value.IsEmpty()) Set.ParkedPrefix.Add(Pair.Key,Pair.Value.Num());
    }
    };
    Chassis();
    const FQuat Gate(FVector::ForwardVector,-Pitch);
    auto Deck=[&](double A,double D,double C,double W,double L,double H,int Tone){
        Part(V(0,-5,Floor)+Gate.RotateVector(FVector(A,-D,C)),FVector(W,L,H),Tone,Gate);
    };
    for(int I=0;I<22;I++){
        Deck(0,(I+.5)*11.,-2.8,238.,10.88,5.6,I==21?Gold:Zinc);
        Deck(0,(I+.5)*11.,-5.66,225.,.7,.4,Iron);
    }
    for(int S:{-1,1}){
        Deck(115.*S,121.,-2.6,6.,242.,5.7,Gold);
        Deck(102.*S,121.,-5.65,5.,236.,.14,White);
        for(int I=0;I<9;I++)Deck(102.*S,14.+I*26.,-5.78,4.,13.,.14,Red);
    }
    // Keep an already prepared load in the moving truck. Clearing the
    // interior on departure discarded its render proxies, then rebuilt
    // every batch together on the first frame of the tailgate animation.
    // With no pre-roll (cold start or upgrade), retain the original reveal.
    const bool Cargo=T>=.222 || (Stream && Set.WorkModels.Contains(70));
    const double Extension=Ease(T,.315,.407);
    if(Extension>.001 || (Stream && Cargo)){
        // The sliding section emerges from under the platform. Keep its
        // ribs at a constant pitch, clipping just the last hidden rib.
        const double Reach=112.*Extension;
        for(int I=0;I<16;I++){
            const double End=Reach-7.*I;
            if(End<=.07){
                if(!Stream) break;
                // Park each hidden rib inside an existing steel section.
                // A fixed instance count avoids clearing and rebuilding the
                // whole gold/zinc batches sixteen times during extension.
                const auto Inside=V(0.,-5.,Floor)+Gate.RotateVector(FVector(0.,-236.5,-2.8));
                Part(Inside,FVector(.1),Zinc,Gate);
                for(int S:{-1,1}) Part(Inside+FVector(S*111.,0.,0.),FVector(.1),Gold,Gate);
                continue;
            }
            const double L=FMath::Min(End,7.),D=End-L*.5;
            const double Fall=solartruck::PalletJack::RibFall(D,Drop);
            Cb(0.,-247.-D,Floor-2.9-.5*Fall,237.,L-.06,5.8-Fall,Zinc);
            for(int S:{-1,1}) Cb(S*115.,-247.-D,Floor-Fall,6.,L-.06,.45,Gold);
        }
        if(Extension>.001) Cb(0.,-247.-Reach,Floor-.2-5.5*Drop,237.,3.,.4,Gold);
        else Part(V(0.,-5.,Floor)+Gate.RotateVector(FVector(0.,-236.5,-2.8)),FVector(.1),Gold,Gate);
    }
    // Smooth wheel contact across the street, pavement and yard. No extra loading ramp.
    auto Ground=[&](const FVector& Point){
        if(Point.X<-1000.){
            const double D=Y-247.-Point.Y;
            return Floor-Drop*(5.5*FMath::Clamp((D-64.)/48.,0.,1.)+
                .4*FMath::Clamp((D-112.)/6.,0.,1.));
        }
        return solartruck::CrossingHeight(B,Point.X);
    };
    if(!Cargo)return;
    const auto F=Track.Forward(),R=FVector(-F.Y,F.X,0.);
    const FQuat Flat(Up,Track.Angle);
    const double Len=StorageOrder && !PanelOrder?120.:solartruck::PackLength(B);
    const double Wide=B.flex()?111.:120.;
    const solartruck::PalletJack Jack(Len,StorageOrder!=nullptr,PanelOrder,Track.Retreat,T);
    const double Yoke=Jack.Yoke,Tail=Jack.Tail;
    const double HingeH=Ground(Track.Center+F*Yoke);
    const double Slope=(HingeH-Ground(Track.Center+F*Tail))/(Yoke-Tail);
    const FQuat Rot=Flat*FQuat(FVector::ForwardVector,-FMath::Atan(Slope));
    const double Lowered=Jack.Lift;
    const auto Origin=Track.Center+Up*(HingeH-Yoke*Slope+Lowered);
    auto Pkg=[&](double A,double D,double C){return Origin+Rot.RotateVector(FVector(A,-D,C));};
    auto Cart=[&](double A,double D,double C,double W,double L,double H,int Color){
        Part(Pkg(A,D,C),FVector(W,L,H),Color,Rot);
    };
    if(PanelOrder){
        UpgradePanelSkid(B,*StorageOrder,Origin,Rot,0.);
    }else if(StorageOrder){
        UpgradeSkid(Origin,Rot);
        UpgradeCarton(Pkg(0.,0.,12.),Rot*FQuat(Up,-.5*UE_PI),*StorageOrder,0.);
    }else{
    // Recess the blocks from the skids. Each tier ends exactly where the
    // next one starts, with no overlapping side faces at the joints.
    for(double A:{-95.,-3.,94.}){
        Cart(A,0.,Jack.RunnerTop*.5,Jack.RunnerWidth,Len,Jack.RunnerTop,0xa5734c);
        for(double D:{-.44,0.,.44}) Cart(A,D*Len,(Jack.RunnerTop+Jack.Underside)*.5,
            Jack.FootWidth,Len*.112,Jack.Underside-Jack.RunnerTop,Timber);
    }
    for(int I=0;I<10;I++){
        Cart(-1.,(I-4.5)*(Len-13.)/9.,(Jack.Underside+Jack.BoardTop)*.5,
            204.,13.,Jack.BoardTop-Jack.Underside,I%3?0xb58a60:0xa5734c);
        for(double A:{-95.,-3.,94.}) Cart(A,(I-4.5)*(Len-13.)/9.,12.05,.8,.8,.22,Iron);
    }
    const solartruck::PanelStack Sheets(B);
    const double HH=FMath::Lerp(Sheets.CoverZ(),13.9,Ease(Open,.38,.93));
    const double Lid=Ease(Open,.03,.56);
    constexpr int Strap=0x236f58, Tape=0xb5824e;
    auto LabelCard=[&](FVector At,FQuat Face,double Scale){
        auto Mark=[&](double A,double D,double C,double W,double L,int Color){
            Part(At+Face.RotateVector(FVector(A,D,C)*Scale),FVector(W,L,.13)*Scale,Color,Face);
        };
        Mark(0.,0.,0.,21.,27.,White);
        Mark(-4.,-10.,.15,10.,1.4,Ink);
        for(int I=0;I<4;I++) Mark(-2.+I*1.1,-6.+I*2.,.15,13.-I*2.,.55,Trim);
        for(int I=0;I<13;I++) Mark(-8.+I*1.3,7.,.15,I%3?.48:.98,7.,Ink);
    };
    for(int S:{-1,1}){
        Cart(-42.+S*(Wide*.5-.7),0.,(HH+12.)*.5,1.4,Len,HH-12.,Paper);
        Cart(-42.,S*(Len*.5-.7),(HH+12.)*.5,Wide,1.4,HH-12.,Edge);
        for(int J:{-1,1}){
            Cart(-42.+J*(Wide*.5+.2),S*Len*.30,(HH+12.)*.5,.48,2.4,HH-12.,Strap);
            Cart(-42.+J*Wide*.5,S*(Len*.5-3.),(HH+12.)*.5,.9,6.1,HH-12.,Edge);
        }
        // Fold back the two scored end flaps. Labels travel with their own flap.
        const auto Wing=Rot*FQuat(FVector::ForwardVector,S*Lid*2.99);
        const auto Fold=Pkg(-42.,S*Len*.5,HH+.8);
        auto Cover=[&](double A,double D,double C){return Fold+Wing.RotateVector(FVector(A,S*D,C));};
        Part(Cover(0.,Len*.25,0.),{Wide+1.,Len*.5-.2,1.6},Paper,Wing);
        Part(Cover(0.,Len*.2,1.),{Wide+1.,2.4,.4},Strap,Wing);
        Part(Cover(0.,Len*.5-1.6,.89),{Wide+1.,2.6,.15},Tape,Wing);
        if(S==1)LabelCard(Cover(16.,Len*.5-19.,1.01),Wing,.91);
    }
    // The same full-size laminate as on the roof lies on the top of
    // the stack. Lower sheets only need their exposed aluminium edges.
    Cart(-42.,0.,12.5,Wide-3.,Len-3.,.8,White);
    if(Lid>.0001 && Sheets.Count>0)
    {
        const double SW=Sheets.ShortSide,SL=Sheets.LongSide;
        const double PadTop=Sheets.TopZ();
        const int Upper=Sheets.Count-1;
        const bool Across=B.panelHeight(0)>B.panelWidth(0);
        Panel(B,Pkg(-42.,0.,Sheets.LayerZ(Upper)),Rot*FQuat(Up,Across?.5*UE_PI:0.));
        for(int Layer=0;Layer<Sheets.Count;++Layer)
        {
            const double Z=Sheets.LayerZ(Layer);
            if(Layer!=Upper) Cart(-42.,0.,Z,SW,SL,Sheets.Gauge,B.flex()?Rubber:Graphite);
            // Compressible edge rails leave the junction box clear and
            // separate each frame, including the bottom sheet from the deck.
            const double Gap=Layer?Sheets.Stride-Sheets.Gauge:Z-Sheets.Gauge*.5-12.9;
            const double RailZ=Z-(Sheets.Gauge+Gap)*.5;
            for(double Side:{-1.,1.})
                Cart(-42.+Side*(SW*.5-2.8),0.,RailZ,5.6,SL-.4,Gap,0xb7af9c);
        }
        // Four moulded L-shaped boots wrap the stack. Only their small
        // top lips cover the glass. Leave the long sides open for inspection.
        for(double Side:{-1.,1.}) for(double End:{-1.,1.})
        {
            const double AX=-42.+Side*(SW*.5+.74),DY=End*(SL*.5+.74);
            const double BootH=PadTop-12.9;
            Cart(AX,End*(SL*.5-5.),12.9+BootH*.5,1.4,10.,BootH,0xeee9dc);
            Cart(-42.+Side*(SW*.5-4.),DY,12.9+BootH*.5,8.,1.4,BootH,0xd7d1bf);
            Cart(-42.+Side*(SW*.5-1.6),End*(SL*.5-5.),PadTop-.4,3.2,10.,.8,0xf5f2e7);
            Cart(-42.+Side*(SW*.5-5.6),End*(SL*.5-1.6),PadTop-.4,4.8,3.2,.8,0xf5f2e7);
        }
    }
    for(int I=0;I<3;I++){
        const auto Zone=solartruck::Carton(B,I+2);
        const double D=Zone.D,W=Zone.W,L=Zone.L;
        const double Opened=Ease(Open,I+1.04,I+1.62),Lower=Ease(Open,I+1.32,I+1.95);
        const double H=FMath::Lerp(I==1&&B.storage()>0.?54.:28.,5.,Lower);
        Cart(61,D,13.,W,L,2.,Edge);
        Cart(61,D,16.,W-2.,L-2.,4.,White);
        for(int S:{-1,1}){
            Cart(61+S*W*.5,D,12.+H*.5,1.4,L,H,Paper);
            Cart(61,D+S*L*.5,12.+H*.5,W,1.4,H,Paper);
            Cart(61+S*W*.5,D,H+12.,1.45,L,.65,Edge);
            for(int J:{-1,1}){
                Cart(61+S*(W*.5-1.7),D+J*(L*.5+.75),12.+H*.5,3.8,.22,H,Tape);
                if(H>18.){
                    const double MarkX=61.+S*6.;
                    Cart(MarkX,D+J*(L*.5+.8),H+3.,.85,.25,6.,Ink);
                    for(int K:{-1,1}) Beam(Pkg(MarkX,D+J*(L*.5+.8),H+6.),Pkg(MarkX+K*1.7,D+J*(L*.5+.8),H+4.),.87,Ink);
                }
            }
            // Raised flaps used to hide the adjacent carton. Fold them
            // under the rim after they clear the actual contents.
            const auto Flap=Rot*FQuat(FVector::RightVector,S*Opened*(2.99+1.46*Lower));
            const auto Hinge=Pkg(61.+S*W*.5,D,H+12.6);
            const double Width=W*.496*(1.-.84*Lower);
            const auto Center=Hinge+Flap.RotateVector(FVector(-S*Width*.5,0.,0.));
            Part(Center,{Width,L,1.},Paper,Flap);
            Part(Center+Flap.RotateVector(FVector(-S*Width*.45,0.,.61)),{3.,L,.21},Tape,Flap);
            if(S==1 && Lower<.65)LabelCard(Center+Flap.RotateVector(FVector(1.,-5.,.66)),Flap,.7*(1.-Lower));
        }
        if(Opened<.001) continue;
        for(int Line=0;Line<Bill.size;++Line){
            using solar::Supply;
            const auto& Stock=Bill.rows[Line];
            const auto Kind=Stock.kind;
            if(solartruck::Parcel(Kind)!=I+2) continue;
            const auto Slot=solartruck::Section(Zone,Bill,Line);
            const double A=Slot.A,C=Slot.D;
            const double Z=18.45+3.*FMath::Sin(UE_PI*Lower);
            Cart(A,C,Z-.26,Slot.W-.5,Slot.L-.5,.49,Line%2?0xd4d3c9:0xe6e1d3);
            if(I==0){
                const bool Long=Kind==Supply::Mount || Kind==Supply::Brace || Kind==Supply::Rail || Kind==Supply::Strap ||
                    Kind==Supply::ShortRail || Kind==Supply::Carrier;
                const double Ratio=Long?4.7:1.25;
                const int Across=FMath::Clamp(FMath::RoundToInt(FMath::Sqrt(Stock.amount*Slot.L/(Slot.W*Ratio))),1,Stock.amount);
                for(int N=0;N<Stock.amount;++N){
                    const auto CellArea=Slot.Grid(N,Stock.amount,Across);
                    const double U=CellArea.A,VV=CellArea.D;
                    const double M=FMath::Min(CellArea.W*.74,CellArea.L*.88/Ratio),L2=Long?CellArea.L*.90:M*1.24;
                    const double Height=FMath::Min(2.,M*.41);
                    if(Long){
                        const bool Band=Kind==Supply::Strap;
                        Cart(U,VV,Z+Height*.5,M,L2,Height,Band?Rubber:Alloy);
                        Cart(U,VV,Z+Height+.08,M*.4,L2*.96,.14,Band?Ink:Dark);
                        Cart(U,VV+L2*.4,Z+Height+.25,M*.96,L2*.11,.4,Band?Iron:Zinc);
                    }
                    else if(Kind==Supply::Stone) Cart(U,VV,Z+1.4,M,L2,2.8,N%2?0x777571:0x89857e);
                    else if(Kind==Supply::FrameBolt || Kind==Supply::Anchor || Kind==Supply::Fixing){
                        Beam(Pkg(U,VV-L2*.4,Z+M*.19),Pkg(U,VV+L2*.4,Z+M*.19),M*.36,Iron,true);
                        Cart(U,VV+L2*.28,Z+M*.28,M*.68,L2*.27,M*.55,Zinc);
                    } else {
                        Cart(U,VV,Z+Height*.5,M,L2,Height,Kind==Supply::ClipSet?Rubber:Iron);
                        Cart(U-M*.32,VV,Z+Height+.29,M*.24,L2,.59,Alloy);
                        if(Kind==Supply::RoofHook || Kind==Supply::Middle || Kind==Supply::BalconyHook) Cart(U+M*.32,VV,Z+Height+.29,M*.24,L2,.59,Alloy);
                        Beam(Pkg(U,VV,Z+Height),Pkg(U,VV,Z+Height+.69),M*.24,Dark,true);
                    }
                }
            }
            if(I==1 && Kind!=Supply::SmartMeter){
                const int Unit=Kind==Supply::Inverter?1:B.dualHMS()?Stock.number:Bill.unit;
                const int Dock=Kind==Supply::Dock?Stock.number:-1;
                const int HeadColumns=Unit==16?Stock.amount:Stock.amount==3?2:1;
                for(int N=0;N<Stock.amount;++N){
                    const auto CellArea=Slot.Grid(N,Stock.amount,HeadColumns);
                    const double U=CellArea.A,VV=CellArea.D;
                    const auto Size=PackedDevice(B,Unit,CellArea,Pkg(U,VV,Z),Rot,Dock);
                    // Open foam cradle with room for the connector tips.
                    const double PadA=(CellArea.W-Size.X-1.6)*.5,PadD=(CellArea.L-Size.Y-1.6)*.5;
                    for(int S:{-1,1}){
                        Cart(U+S*(Size.X*.5+.4+PadA*.5),VV,Z+.59,PadA,CellArea.L-.8,1.2,0xcacdd0);
                        Cart(U,VV+S*(Size.Y*.5+.4+PadD*.5),Z+.59,Size.X+.79,PadD,1.2,0xcacdd0);
                    }
                }
            }
            if(I==1 && Kind==Supply::SmartMeter && (B.dtsuMeter() || B.solixMeter())){
                MeterAssembly(Pkg(A,C,Z-.015),Rot,B.solixMeter());
                continue;
            }
            if(I==1 && Kind==Supply::SmartMeter && NamedMeter(B)){
                PackedMeterSet(Pkg(A,C,Z-.015),Rot,B.meterId,Slot.W,Slot.L);
                continue;
            }
            if(I==1 && Kind==Supply::SmartMeter){
                const double WA=FMath::Min(Slot.W*.83,(Slot.L-2.)/1.29),WL=WA*1.29;
                Cart(A,C,Z+2.1,WA,WL,4.2,White);
                Cart(A,C,Z+4.41,WA*.65,WL*.96,.45,0xe9efe9);
                Cart(A,C,Z+4.73,WA*.35,WL*.72,.21,0x143748);
                Cart(A,C,Z+4.89,WA*.055,WL*.46,.14,0x93a7a5);
                Cart(A-WA*.25,C+WL*.29,Z+4.73,WA*.084,WL*.081,.25,B.meterLan?Blue:Mint);
                for(int S:{-1,1}) for(int J=-3;J<=3;++J){
                    const double U=A+S*WA*.41,VV=C+J*WL*.13;
                    Beam(Pkg(U,VV,Z+4.13),Pkg(U,VV,Z+4.28),WA*.084,Graphite,true);
                    Cart(U,VV,Z+4.31,WA*.012,WA*.057,.08,Alloy);
                }
            }
            if(I==2 && Kind==Supply::Connector){
                PackedConnectors(Pkg(A,C,Z-.015),Rot,Slot.W,Slot.L,Stock.amount);
            }
            else if(I==2 && Kind==Supply::YBranch){
                PackedBranches(Pkg(A,C,Z),Rot,Slot.W,Slot.L,Stock.number,Stock.amount);
            }
            else if(I==2){
                const bool AC=Kind!=Supply::DC;
                const int Reels=AC?1:Stock.amount;
                for(int N=0;N<Reels;++N){
                const auto Coil=Slot.Grid(N,Reels,Reels>1?2:1);
                const double Radius=FMath::Min(Coil.L*.41,Coil.W*.39),Gauge=FMath::Min(1.43,Radius*.21);
                const double Level=Z+Gauge*.6;
                for(int K=0;K<(AC?1:2);++K)for(int J=0;J<26;++J){
                    auto Ring=[&](int Q){return Pkg(Coil.A+(Radius-Gauge*K)*FMath::Cos(Q*UE_PI/13.),
                        Coil.D+(Radius-Gauge*K)*FMath::Sin(Q*UE_PI/13.),Level);};
                    Beam(Ring(J),Ring(J+1),Gauge,K?0xa73121:Rubber,true);
                }
                for(int S:{-1,1}){
                    Cart(Coil.A+S*(Radius-.34*Gauge),Coil.D,Level+.41*Gauge,Gauge*2.7,Gauge*1.45,Gauge*.67,AC?Gold:White);
                    const double U=Coil.A+S*Radius*.21;
                    Beam(Pkg(U,Coil.D-Radius*.47,Level),Pkg(U,Coil.D+Radius*.32,Level),Gauge*1.36,Ink,true);
                    Beam(Pkg(U,Coil.D+Radius*.32,Level),Pkg(U,Coil.D+Radius*.53,Level),Gauge*.72,Alloy,true);
                }
                }
            }
        }
    }
    }
    // Long forks, tandem load rollers, steering wheels and a pump beneath the tiller.
    const auto Pivot=Track.Center+F*Yoke+Up*HingeH;
    auto JackAt=[&](double A,double D,double C){return Pivot+R*A+F*D+Up*C;};
    // The steering axle swivels through the bend before the whole load turns.
    const double Steer=FMath::Clamp((solartruck::Route(Steps+.32,Y,StopPoint).Angle-
        solartruck::Route(Steps-.32,Y,StopPoint).Angle)/.1664,0.,1.);
    const double Walking=Ease(T,.315,.35)*(1.-Ease(T,.459,.495))+
        Ease(T,.64,.662)*(1.-Ease(T,.918,.94))+Ease(T,.95,.961)*(1.-Ease(T,.986,1.));
    // CMU 143_39 supplies two successive backward gait cycles. Blend the
    // measured response to a load (81_07) before solving the two bar grips.
    const double StrideTime=solartruck::Gait(Steps);
    const double PhaseStep=StrideTime-.5;
    const auto Motion=solarmotion::stride(StrideTime,Walking);
    const double Support=Motion.Shift/3.36;
    const double Roll=Motion.PelvisYaw/.075;
    const auto Axle=FQuat(Up,.74*Steer).RotateVector(R);
    const FQuat BarTurn(Up,.435*Steer+.017*Roll);
    const auto Tow=BarTurn.RotateVector(F),AcrossBar=BarTurn.RotateVector(R);
    auto WheelHeight=[&](const FVector& Hub,double Radius,double SpanY){
        if(Hub.X>=-1000.) return Ground(Hub);
        return Floor+Jack.WheelBase(Y-247.-Hub.Y-SpanY,Radius,Drop);
    };
    const double BladeTop=Jack.BladeTop;
    for(int S:{-1,1}){
        const double Lane=Jack.Lane*S;
        const double Start=Tail+8.8,End=Yoke-Jack.BridgeFront;
        Cart(Lane,(Start+End)*.5,BladeTop-2.3,Jack.ForkWidth,End-Start,4.6,Gold);
        Cart(Lane,Tail,BladeTop-Jack.Cap*.5,Jack.ForkWidth-2.8,17.6,Jack.Cap,Gold);
        Cart(Lane,Tail-9.6,BladeTop-1.6,14.7,1.6,3.2,Gold);
        for(double Side:{-6.8,6.8})
            Cart(Lane+Side,Tail,BladeTop-1.84,1.4,17.6,3.68,Gold);
        for(double K:{-1.,1.}){
            const auto Hub=Track.Center+F*(Tail+4.4*K)+R*Lane;
            const auto Roller=Hub+Up*(WheelHeight(Hub,Jack.LoadRadius,5.9*FMath::Abs(R.Y))+Jack.LoadRadius);
            Beam(Roller-R*5.9,Roller+R*5.9,Jack.LoadRadius*2.,Rubber,true);
            Beam(Roller-R*7.1,Roller+R*7.1,3.8,Alloy,true);
            for(double Side:{-6.68,6.68})
                Beam(Roller+R*Side,Pkg(Lane+Side,Tail+2.9,BladeTop-2.17),1.39,Iron,true);
        }
        const auto HubXY=Pivot+Axle*(S*8.)+F*2.;
        const auto Wheel=HubXY+Up*(Jack.SteerRadius+WheelHeight(HubXY,Jack.SteerRadius,3.4*FMath::Abs(Axle.Y))-HingeH);
        Beam(Wheel-Axle*3.4,Wheel+Axle*3.4,2.*Jack.SteerRadius,Ink,true);
        Beam(Wheel-Axle*3.7,Wheel+Axle*3.7,10.6,Zinc,true);
        Beam(Wheel-Axle*4.,Wheel+Axle*4.,5.4,Dark,true);
        Beam(Wheel-Axle*(S*4.),JackAt(0.,2.,Jack.SteerRadius),4.,Iron,true);
        // Two fork heels outside the wheel sweep, joined by a raised arch.
        // The small storage skid uses a narrower pair of heels.
        const double Outer=Jack.Lane+8.;
        Cart(S*(Outer+Jack.BridgeHalfGap)*.5,Yoke-Jack.BridgeFront*.5,10.,
            Outer-Jack.BridgeHalfGap,Jack.BridgeFront,11.,Gold);
        Beam(Pkg(S*(Jack.Lane-3.),Yoke-4.5,12.),Pkg(S*13.,Yoke-4.5,Jack.BridgeBottom+3.),5.2,Gold);
    }
    Cart(0,Yoke-3.,Jack.BridgeBottom+3.,31.,12.,6.,Gold);
    Beam(JackAt(0.,2.,Jack.SteerRadius),JackAt(0.,0.,20.),5.,Iron,true);
    Beam(JackAt(0.,0.,19.),JackAt(0.,0.,31.),10.,Ink,true);
    Beam(JackAt(0.,0.,28.),JackAt(0.,0.,36.+Lowered),6.,Alloy,true);
    const double Brake=Ease(T,.917,.948)*(1.-Ease(T,.95,.967));
    const double PushOff=Ease(T,.304,.323)*(1.-Ease(T,.327,.352))+
        Ease(T,.623,.642)*(1.-Ease(T,.65,.667))+Ease(T,.944,.954)*(1.-Ease(T,.958,.969))*.53;
    const double BarD=25.+Walking*(7.+1.2*Support*Support)+Brake*8.+PushOff*4.+Steer*2.;
    const double BarH=32.+FMath::Sqrt(76.*76.-BarD*BarD);
    const auto Handle=Pivot+Tow*BarD+Up*BarH;
    const auto JointPin=Pivot+Up*32.;
    const auto Stem=FMath::Lerp(JointPin,Handle,.76);
    Beam(JointPin,Stem,4.7,Ink,true);
    Beam(JointPin,FMath::Lerp(JointPin,Handle,.25),5.9,Gold,true);
    Beam(JointPin-AcrossBar*5.6,JointPin+AcrossBar*5.6,5.4,Iron,true);
    if(HasModel(87) && HasModel(88) && HasModel(89))
    {
        // The tubular loop rotates around its grip axis. Its lower cross
        // tube is 0.24 x 76 cm from the axis, exactly on the pump stem.
        const FQuat Loop=BarTurn*Flat*FQuat(FVector::ForwardVector,FMath::Asin(BarD/76.));
        const auto LeverPin=Handle+Loop.RotateVector(FVector(0.,0.,-5.23));
        Model(87,Handle,Loop);
        Model(88,Handle,Loop);
        Model(89,LeverPin,Loop*FQuat(FVector::RightVector,-.224*Brake));
    }
    else
    {
        // Narrow the bar at the two moulded grips. The baked contact loop and
        // the 28 mm grip share an axis, including through the release stroke.
        Beam(Handle-AcrossBar*9.,Handle+AcrossBar*9.,3.32,Rubber,true);
        for(double S:{-1.,1.}){
            const auto End=Handle+AcrossBar*(22.*S),Corner=Stem+AcrossBar*(17.*S);
            auto Bar=[&](double A){return Handle+AcrossBar*(S*A);};
            Beam(Bar(8.9),Bar(19.65),2.8,Rubber,true);
            Beam(Bar(8.33),Bar(8.98),3.58,Ink,true);
            Beam(Bar(19.52),Bar(22.1),3.47,Ink,true);
            Beam(Bar(19.49),Bar(20.02),3.65,Trim,true);
            Beam(Stem,Corner,3.6,Ink,true);
            Beam(Corner,End,4.,Rubber,true);
            Ellipsoid(End,{4.2,4.2,4.2},Rubber);
        }
        Beam(Stem,Handle-Up*4.,2.,Iron,true);
        const auto Valve=Handle-Up*(5.-2.4*Brake);
        Beam(Handle-Up*5.,Valve+AcrossBar*10.,2.2,Red,true);
    }

    // Keep a complete procedural fallback for an uncooked development build.
    // Never mix different pivots from a partially imported set of clothes.
    bool Dressed=true;
    for(int Id=70;Id<=86;++Id) if(!HasModel(Id)){ Dressed=false; break; }
    constexpr int Cloth=0x203147, KneePad=0x131e2c, Skin=0xbf8766, Hair=0x47372e;
    const double Lead=Len*.5+Jack.Heel+72.;
    auto BodyAt=[&](const solartruck::Track& Key){
        return Key.Center+Key.Forward()*(Lead+Key.Retreat*(Len-4.));
    };
    const auto Base=BodyAt(Track);
    const double Shift=Support;
    const double Bounce=.5*Walking+Motion.Rise*.30;
    const double Breath=FMath::Sin(T*solar::freightSeconds*1.79+.44);
    const double Settle=Ease(T,.603,.632)*(1.-Ease(T,.632,.656));
    // Sink into the pull before the wheels turn, then absorb the stop with
    // the knees and shoulder girdle. These keys also work on a paused lift.
    const double Brace=Ease(T,.291,.309)*(1.-Ease(T,.310,.329))+
        Ease(T,.609,.628)*(1.-Ease(T,.628,.648));
    const double Coast=Ease(T,.459,.492)*(1.-Ease(T,.493,.517))+
        Ease(T,.907,.936)*(1.-Ease(T,.938,.955));
    const double LookPath=Ease(T,.358,.411)*(1.-Ease(T,.451,.503))+
        Ease(T,.562,.621)*(1.-Ease(T,.680,.749));
    const double ShoulderCheck=Ease(T,.741,.807)*(1.-Ease(T,.865,.923));
    // The eyes lead the head (OperatorExpression), then the shoulders catch
    // up. The two grips remain locked while the elbows absorb this turn.
    const double FollowPath=Ease(T,.374,.430)*(1.-Ease(T,.465,.508))+
        Ease(T,.582,.638)*(1.-Ease(T,.687,.752));
    const double FollowCheck=Ease(T,.759,.827)*(1.-Ease(T,.873,.929));
    const double CounterTurn=-.236*FollowPath+.246*FollowCheck+.216*Steer;
    const FQuat HipYaw(Up,Track.Angle+Motion.PelvisYaw+.54*Steer);
    const FQuat HipTurn=HipYaw*FQuat(FVector::RightVector,-Motion.PelvisRoll);
    const FQuat RibTurn(Up,Track.Angle+Motion.ChestYaw+CounterTurn);
    const auto HipSide=HipTurn.RotateVector(FVector::ForwardVector);
    const auto ArmSide=RibTurn.RotateVector(FVector::ForwardVector);
    const auto CenterXY=Base+HipYaw.RotateVector(FVector::ForwardVector)*Motion.Shift+
        R*(Steer*4.)+F*(Motion.Travel-PushOff*1.6);
    // Keep the planted ankle fixed in world coordinates. Pitch around the
    // sole on ramps instead of clipping the toes into the rising surface.
    struct FBootPose { FVector BasePoint,Ankle,HipOffset; FQuat Rotation; };
    FBootPose Feet[2];
    // Bend before reaching a change in grade. Waiting until the lower
    // tread actually lands would jerk the pelvis down in one frame.
    const double Grade=FMath::Max(FMath::Abs(Ground(Base+F*40.)-Ground(Base-F*40.)),
        .56*FMath::Abs(Ground(Base+F*72.)-Ground(Base-F*72.)));
    const double Descent=FMath::Max(0.,Ground(Base)-Ground(Base+F*54.));
    double Weight=Ground(Base)+92.64+Walking*.55+Motion.Rise-Brake*3.12-PushOff*2.84-
        Settle*1.35-1.42*Brace-1.64*Coast-.39*Grade-.34*Descent-.87*Steer;
    constexpr double Leg=45.1;
    for(int S:{-1,1}){
        const double Odd=S>0?1.:0.;
        const double Cycle=2.*std::floor((PhaseStep-Odd+1.)*.5)+Odd;
        const double Flight=FMath::Clamp((PhaseStep-Cycle+.48)/.96,0.,1.);
        const auto StepPose=solarmotion::boot(int(Cycle),Flight);
        const double Swing=StepPose.Progress;
        auto Contact=[&](double Index){
            return solartruck::Route(solartruck::FootKey(Index+.5),Y,StopPoint);
        };
        const auto First=Contact(Cycle-1.),Last=Contact(Cycle+1.);
        auto Bearing=[&](double Index,const solartruck::Track& Key){
            const auto Heading=Key.Forward();
            const auto Tangent=BodyAt(Contact(Index+.32))-BodyAt(Contact(Index-.32));
            const auto Across=FVector(-Heading.Y,Heading.X,0.);
            if(Tangent.IsNearlyZero()) return Key.Angle;
            return Key.Angle+.79*FMath::Atan2(FVector::DotProduct(Tangent,Across),
                FVector::DotProduct(Tangent,Heading));
        };
        const double FirstYaw=Bearing(Cycle-1.,First),LastYaw=Bearing(Cycle+1.,Last);
        auto Plant=[&](const solartruck::Track& Key,double Yaw){
            const auto Across=FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.);
            return BodyAt(Key)+Across*(S*12.69);
        };
        const double Facing=FMath::Lerp(FirstYaw,LastYaw,Swing);
        const FQuat Heading(Up,Facing-S*.093+StepPose.Yaw);
        const auto Along=Heading.RotateVector(FVector::RightVector);
        const auto Out=Heading.RotateVector(FVector::ForwardVector);
        // A straight chord on the bend would carry the outer shoe through
        // the planted one. Follow the operator's arc as the yoke turns.
        const auto Chord=FMath::Lerp(Plant(First,FirstYaw),Plant(Last,LastYaw),Swing);
        const auto StepArc=Plant(Contact(Cycle-1.+2.*Swing),Facing);
        const double Curve=FMath::Clamp(FMath::Abs(LastYaw-FirstYaw)*1.64,0.,1.);
        const double Free=Swing*(1.-Swing)*4.;
        const auto Sole=FMath::Lerp(Chord,StepArc,Curve)+Out*(StepPose.Side+S*Free*1.78);
        const double HeelZ=Ground(Sole-Along*7.),ToeZ=Ground(Sole+Along*16.);
        const double PitchAngle=FMath::Atan((ToeZ-HeelZ)/23.)+StepPose.Pitch;
        const double Camber=FMath::Atan((Ground(Sole-Out*5.)-Ground(Sole+Out*5.))*.1);
        auto& Foot=Feet[S>0?1:0];
        Foot.Rotation=Heading*FQuat(FVector::ForwardVector,PitchAngle)*FQuat(FVector::RightVector,Camber);
        // The two rows of tread blocks are not symmetric near the toe.
        // Sample their actual lowest vertices from MakeSuit.boot(), mirrored
        // for the right last. The planted boot stays fixed in world space.
        constexpr double Treads[][4]={
            {-1.9812,1.9812,-6.07,-.04},{-2.3241,2.3241,-3.92,-.04},
            {-2.43332,2.43332,-1.68,-.04},{-2.67208,2.67208,4.23,-.04},
            {-2.81432,2.81432,6.46,-.04},{-2.9083,2.9083,8.69,-.04},
            {-3.01924,2.75672,10.97,-.04},{-3.16771,2.27805,13.23,-.04},
            {-3.07853,1.74239,15.45,.07397},{-2.49864,1.13864,17.51,.40045},
            {-2.49864,1.13864,18.405,.60045}
        };
        double ContactZ=-100.;
        for(const auto& Row:Treads) for(int EdgeIndex:{0,1}){
            const auto SolePoint=Foot.Rotation.RotateVector(FVector(S*Row[EdgeIndex],Row[2],Row[3]));
            ContactZ=FMath::Max(ContactZ,Ground(Sole+SolePoint)-SolePoint.Z);
        }
        const auto AnkleOffset=Foot.Rotation.RotateVector(FVector(0.,-.6,10.7));
        const double AnkleZ=Ground(Sole)+10.74+StepPose.Lift*1.12-AnkleOffset.Z;
        const double Clearance=1.94*Free;
        const double Excess=AnkleZ-ContactZ-Clearance;
        const double Extra=.5*(Excess+FMath::Sqrt(Excess*Excess+.81*Free*Free));
        Foot.BasePoint=Sole+Up*(ContactZ+Clearance+Extra*Ease(Clearance,.0,.56));
        Foot.Ankle=Foot.BasePoint+AnkleOffset;
        Foot.HipOffset=HipSide*(S*9.4);
        const auto Delta=Foot.Ankle-CenterXY-Foot.HipOffset;
        const double MaxReach=FMath::Sqrt(FMath::Max(0.,4.*Leg*Leg-Delta.X*Delta.X-Delta.Y*Delta.Y-31.));
        const double Limit=Delta.Z+MaxReach;
        Weight=.5*(Weight+Limit-FMath::Sqrt((Weight-Limit)*(Weight-Limit)+6.76));
    }
    const auto Hips=CenterXY+Up*Weight;
    const double Lean=-5.34+Walking*7.35+Motion.Lean-Brake*4.3+PushOff*4.2-.46*Breath-
        3.08*Brace-2.37*Coast;
    const auto Chest=Hips+F*Lean+R*(Steer*2.73+Motion.Sway)+
        Up*(50.2-.62*Brake-.58*PushOff+.24*Breath);
    const auto Spine=(Chest-Hips).GetSafeNormal();
    const auto Torso=FQuat::FindBetweenNormals(Up,Spine)*RibTurn*
        FQuat(FVector::RightVector,-Motion.ChestRoll);
    // Let the fleece compress slightly at the waist when taking the load.
    // The collar, shoulder seams and reflective bands use the same frame.
    const double FoldRate=Dressed?(.46*Brace+.37*Brake+.29*PushOff+.16*Coast):0.;
    const FVector VestFit(1.+.014*FoldRate,1.+.022*FoldRate+(Dressed?.008*Breath:0.),1.-.026*FoldRate);
    auto Seam=[&](double X,double D,double Z){
        return Hips+Torso.RotateVector({X*VestFit.X,D*VestFit.Y,Z*VestFit.Z});
    };
    auto Oval=[&](FVector Point,double W,double L,double H,int Tone){
        Part(Point,{W,L,H},Tone,Flat,2);
    };
    auto Joint=[&](FVector A,FVector End,FVector Bend,double Upper,double Lower){
        const double Span=FMath::Max(.01,(End-A).Size());
        const auto Axis=(End-A).GetSafeNormal();
        const auto Normal=(Bend-Axis*FVector::DotProduct(Axis,Bend)).GetSafeNormal();
        const double Along=(Span*Span+Upper*Upper-Lower*Lower)/(2.*Span);
        return A+Axis*Along+Normal*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
    };
    auto Sleeve=[&](FVector A,FVector End,double D,double EndD,int Tone){
        const auto Half=FMath::Lerp(A,End,.52);
        Beam(A,Half,D,Tone,true);
        Beam(Half,End,EndD,Tone,true);
        const auto Axis=(End-A).GetSafeNormal();
        Part(Half,{D+1.,D+1.,(End-A).Size()+D*.6},Tone,FQuat::FindBetweenNormals(Up,Axis),2);
    };
    for(int S:{-1,1}){
        const auto& Foot=Feet[S>0?1:0];
        const auto& Shoe=Foot.Rotation;
        const auto Hip=Hips+Foot.HipOffset;
        const auto Ankle=Foot.Ankle;
        const auto KneeBend=HipYaw.RotateVector(FVector(S*.127+Motion.Knee[S>0?1:0],1.,0.));
        const auto Knee=Joint(Hip,Ankle,KneeBend,Leg,Leg);
        if(Dressed)
        {
            // The pad bisects the thigh and shin, following knee flexion
            // independently of the cargo pocket and the boot.
            const FQuat Thigh=FRotationMatrix::MakeFromZX(Hip-Knee,HipSide).ToQuat();
            const auto Outside=Foot.Rotation.RotateVector(FVector::ForwardVector);
            const FQuat Shin=FRotationMatrix::MakeFromZX(Knee-Ankle,HipSide+Outside).ToQuat();
            const auto Axis=(Hip-Ankle).GetSafeNormal();
            const auto Front=(Knee-(Hip+Ankle)*.5).GetSafeNormal();
            const auto KneeSide=FVector::CrossProduct(Front,Axis);
            const FQuat Guard=FRotationMatrix::MakeFromZX(Axis,HipSide+KneeSide+Outside*.5).ToQuat();
            const double Flexion=FMath::Clamp((2.*Leg-(Hip-Ankle).Size())/18.,0.,1.);
            Model(S>0?76:77,Foot.BasePoint,Shoe);
            Model(S>0?73:74,Knee,Thigh,{1.,1.,(Hip-Knee).Size()/43.6});
            Model(75,Ankle,Shin,{1.,1.,(Knee-Ankle).Size()/43.6});
            Model(86,Knee+Front*(.46*Flexion),Guard,{1.,1.,1.-.075*Flexion});
        }
        else
        {
            auto Toe=[&](double D,double Z){return Foot.BasePoint+Shoe.RotateVector(FVector(0.,D,Z));};
            // Rounded safety cap, separate heel block and tread under the forefoot.
            Part(Toe(4.,2.85),{11.55,24.,1.61},Ink,Shoe);
            Part(Toe(-3.39,1.51),{10.84,10.28,3.02},Ink,Shoe);
            Part(Toe(9.5,1.41),{11.86,14.3,2.81},Ink,Shoe);
            Beam(Toe(13.45,.58),Toe(13.45,3.44),10.75,Ink,true);
            Part(Toe(4.39,6.45),{12.31,26.8,10.13},KneePad,Shoe,2);
            Part(Toe(12.88,5.08),{12.51,12.69,7.23},Ink,Shoe,2);
            Part(Toe(-.54,10.18),{12.48,15.87,14.7},Ink,Shoe,2);
            for(int J=0;J<3;J++)Part(Toe(4.8+1.94*J,11.85-.73*J),{6.92,.71,.83},Trim,Shoe);
            Sleeve(Hip,Knee,18.3,14.6,Cloth);
            Sleeve(Knee,Ankle,14.6,11.8,Cloth);
            Oval(Knee,15.15,16.,16.12,Cloth);
            Oval(Knee-F*5.74,12.36,6.2,15.66,KneePad);
            const auto LegRot=FQuat::FindBetweenNormals(Up,(Hip-Knee).GetSafeNormal())*HipTurn;
            const auto Pocket=FMath::Lerp(Hip,Knee,.429)+HipSide*(S*7.84);
            Part(Pocket,{3.62,13.16,14.84},KneePad,LegRot);
            Part(Pocket+LegRot.RotateVector(FVector(S*.27,0.,4.69)),{3.71,13.54,3.55},Cloth,LegRot);
            Beam(FMath::Lerp(Knee,Ankle,.59),FMath::Lerp(Knee,Ankle,.7),14.67,Alloy,true);
            Beam(FMath::Lerp(Knee,Ankle,.84),FMath::Lerp(Knee,Ankle,.94),13.75,KneePad,true);
        }

        // Local Y is the grip axis. Rotation about it is the wrist flex;
        // it cannot translate any knuckle along or through the handrail.
        const auto GripPoint=Handle+AcrossBar*(S*14.15);
        const double Flex=.058+.092*PushOff-.078*Brake+.031*S*Roll+.019*Bounce+
            .04*Brace-.053*Coast-.079*S*Steer;
        const FQuat Palm=FRotationMatrix::MakeFromXY(-Tow,-AcrossBar).ToQuat()*
            FQuat(FVector::RightVector,Flex);
        const auto Wrist=GripPoint+Palm.RotateVector(FVector(-9.97,-S*.69,2.38));
        // Let the outside shoulder follow the bar on the bend. The elbows
        // fold outwards on compression rather than slipping into the vest.
        const auto Socket=Seam(S*19.68,.74,45.46)+
            Up*(PushOff*.72+.41*Brace-.48*Brake)-Tow*(.56*PushOff+.83*S*Steer);
        const auto ToGrip=Wrist-Socket;
        const auto Shoulder=Socket+ToGrip.GetSafeNormal()*(2.76*Ease(ToGrip.Size(),54.,61.));
        const auto Pole=F*(.82+Motion.Elbow[S>0?1:0])+
            ArmSide*(S*(.54+.074*Walking+.18*Coast+.12*Brake+.095*Brace))-Up*.79;
        const auto Elbow=Joint(Shoulder,Wrist,Pole,31.8,27.7);
        if(Dressed)
        {
            const FQuat SleeveTop=FRotationMatrix::MakeFromZX(Shoulder-Elbow,ArmSide*double(S)).ToQuat();
            const FQuat SleeveEnd=FRotationMatrix::MakeFromZX(Elbow-Wrist,AcrossBar).ToQuat();
            const FQuat Back=Palm*FQuat(Up,UE_PI);
            const FQuat Fore=FQuat::FindBetweenNormals(Back.GetAxisX(),(Elbow-Wrist).GetSafeNormal())*Back;
            const FQuat Cuff=FQuat::Slerp(Back,Fore,.83);
            Model(78,Elbow,SleeveTop,FVector(1.,1.,(Shoulder-Elbow).Size()/31.8));
            Model(79,Wrist,SleeveEnd,FVector(1.,1.,(Elbow-Wrist).Size()/27.7));
            Model(80,Wrist-Back.GetAxisX()*.25,Cuff,FVector(1.05,1.035,1.044));
            const int Hand=S<0?81:83;
            Model(Hand,GripPoint,Palm);
            Model(Hand+1,GripPoint,Palm);
        }
        else
        {
            Sleeve(Shoulder,Elbow,13.11,11.68,Cloth);
            Sleeve(Elbow,Wrist,10.97,8.52,Cloth);
            Oval(Shoulder,14.56,16.79,15.02,Cloth);
            Oval(Elbow,11.93,12.85,12.54,KneePad);
            Beam(FMath::Lerp(Shoulder,Elbow,.31),FMath::Lerp(Shoulder,Elbow,.461),14.6,Alloy,true);
            Beam(FMath::Lerp(Elbow,Wrist,.76),Wrist,9.87,Ink,true);
            Beam(FMath::Lerp(Elbow,Wrist,.74),FMath::Lerp(Elbow,Wrist,.81),10.37,HiViz,true);
            auto Glove=[&](FVector Point,double W,double L,double H,int Tone){
                Part(Point,{W,L,H},Tone,BarTurn*Flat,2);
            };
            Glove(GripPoint+Tow*3.71+Up*2.61,10.38,14.83,8.89,Rubber);
            for(int J=0;J<4;J++){
                const auto Finger=GripPoint+AcrossBar*(J*2.13-3.18);
                Glove(Finger-Tow*2.35,2.27,3.16,6.61,Ink);
                Glove(Finger-Up*2.24,2.24,5.24,2.27,Ink);
            }
            Glove(GripPoint-AcrossBar*(S*4.53)+Tow*2.18,3.56,4.35,7.38,Ink);
        }
    }
    if(Dressed)
    {
        Model(72,Hips,HipTurn);
        Model(70,Hips,Torso,VestFit);
        Model(71,Hips,Torso,VestFit);
    }
    else
    {
        Part(Hips,{38.6,27.28,24.32},Cloth,HipTurn,2);
        auto Vest=[&](double A,double D,double Z){
            return Hips+Torso.RotateVector(FVector(A,-D,Z));
        };
        // A fitted waist, rolled hem and a sloping shoulder line avoid exposing
        // the hip or collar through the reflective bands when the spine turns.
        Part(Vest(0.,0.,4.8),{38.,28.4,6.45},KneePad,Torso,1);
        Part(Vest(0.,0.,17.2),{39.5,28.6,24.1},HiViz,Torso,1);
        Part(Vest(0.,0.,34.5),{40.5,29.3,18.3},HiViz,Torso,1);
        Part(Vest(0.,0.,43.36),{41.15,29.63,12.72},HiViz,Torso,2);
        Part(Vest(0.,0.,6.1),{39.92,28.96,2.1},0xe38b14,Torso,1);
        for(double Z:{13.,20.})Part(Vest(0.,0.,Z),{40.1,29.22,3.8},White,Torso,1);
        for(int S:{-1,1}){
            for(int J:{-1,1}){
                // Reflective tape wraps the chest instead of floating above it.
                Part(Vest(S*9.41,J*12.69,32.65),{4.24,1.14,24.31},White,
                    Torso*FQuat(FVector::UpVector,S*J*.364));
                Part(Vest(S*9.41,J*9.21,46.6),{4.24,1.25,8.35},White,
                    Torso*FQuat(FVector::ForwardVector,-J*1.08));
            }
            Part(Vest(S*9.41,0.,48.49),{4.23,11.86,1.18},White,Torso);
        }
        Part(Vest(0.,-14.43,26.21),{1.11,1.06,38.94},KneePad,Torso);
        Part(Vest(-7.93,-13.02,34.81),{7.9,1.3,7.4},Cloth,Torso*FQuat(FVector::UpVector,.32));
        Part(Vest(-7.93,-13.67,34.81),{6.5,.71,4.2},White,Torso*FQuat(FVector::UpVector,.32));
        Part(Vest(0.,.31,46.24),{23.8,22.58,10.15},Cloth,Torso,2);
    }

    // Express the desired heading once in route space. Cancel most of the
    // recorded chest oscillation while holding a gaze through a stride.
    // Briefly look past the new fixation, then settle. The eyes compensate
    // for that extra rotation while the lower neck turns with the shoulders.
    const double SettleYaw=-.069*Ease(T,.393,.411)*(1.-Ease(T,.411,.435))-
        .074*Ease(T,.601,.619)*(1.-Ease(T,.619,.642))+
        .077*Ease(T,.789,.807)*(1.-Ease(T,.807,.834));
    const double Glance=-.036-.992*LookPath+.968*ShoulderCheck+.18*Steer-
        CounterTurn-.72*Motion.ChestYaw+.009*Breath+SettleYaw;
    const double Down=Ease(T,.285,.305)*(1.-Ease(T,.344,.379))+
        .64*Ease(T,.478,.511)*(1.-Ease(T,.544,.583))+
        .79*Ease(T,.91,.934)*(1.-Ease(T,.96,.994));
    const double Dip=-.084*Ease(T,.414,.429)*(1.-Ease(T,.431,.45))-
        .108*Ease(T,.609,.623)*(1.-Ease(T,.625,.644))-.057*Coast+.038*PushOff;
    const double Nod=-.155-.152*Brake-.102*Down+.113*(LookPath+ShoulderCheck)+
        .009*Roll+.008*Breath+Dip;
    const auto Level=FQuat::Slerp(Torso,RibTurn,.79);
    const FQuat Face=Level*FQuat(Up,Glance)*FQuat(FVector::ForwardVector,Nod)*
        FQuat(FVector::RightVector,-.012*Shift+.018*LookPath-.022*ShoulderCheck);
    const bool Portrait=HasModel(99) && HasModel(100) && HasModel(101) && HasModel(102) &&
        HasModel(103) && HasModel(104) && HasModel(42) && HasModel(43) &&
        HasModel(44) && HasModel(45);
    // Pin the lower neck to the actual zip-neck fleece (MakeSuit.stand_collar).
    // The top joint and the skin shader in MakeComplexion share this pivot.
    const auto Collar=Seam(0.,1.2,52.4);
    const auto NeckRot=FQuat::Slerp(Torso,Face,.39+.065*(FollowPath+FollowCheck)+.04*Brake);
    const auto NeckTop=Collar+NeckRot.RotateVector(FVector(0.,.32,5.12));
    const auto Head=NeckTop+Face.RotateVector(FVector(0.,2.42,9.33));
    // The operator's glasses, headband and shell keep the original fittings.
    // Require a coherent face, mouth, waterline and both eyeballs together.
    if(Portrait)
    {
        const FQuat Relative=(Face.Inverse()*NeckRot).GetNormalized();
        const double Sign=Relative.W<0.?-1.:1.;
        OperatorNeck=FLinearColor(float(Sign*Relative.X),float(Sign*Relative.Y),
                                 float(Sign*Relative.Z),float(Sign*Relative.W));
        for(int Id=99;Id<=102;++Id) Model(Id,Head,Face);
        for(int Id=42;Id<=45;++Id) Model(Id,Head,Face);
        OperatorExpression(Head,Face,T,LookPath,ShoulderCheck,SettleYaw,Dip);
        return;
    }
    const auto NeckBase=Collar-NeckRot.RotateVector(FVector(0.,0.,2.6));
    if(Dressed) Model(85,NeckBase,NeckRot);
    else Part((NeckBase+NeckTop)*.5,{12.52,12.76,18.64},Skin,NeckRot,2);
    if(HasModel(40) && HasModel(41) && HasModel(42) && HasModel(43) &&
       HasModel(44) && HasModel(45) && HasModel(46))
    {
        for(int Id=40;Id<=45;++Id) Model(Id,Head,Face);
        Gaze(Head,Face,T,LookPath,ShoulderCheck);
        return;
    }
    auto Feature=[&](double A,double D,double Z,double W,double L,double H,int Tone){
        Part(Head+Face.RotateVector(FVector(A,D,Z)),{W,L,H},Tone,Face,2);
    };
    Feature(0.,-1.,1.,18.7,20.6,23.,Hair);
    Feature(0.,1.8,-1.,17.6,18.2,23.,Skin);
    Feature(0.,4.,-7.4,14.1,12.6,9.7,Hair);
    Feature(0.,8.4,-5.7,9.,5.4,4.2,Skin);
    Feature(0.,10.8,-5.9,5.1,1.1,.64,Hair);
    for(int S:{-1,1}){
        Feature(S*8.8,.2,-1.,2.9,4.4,6.1,Skin);
        Feature(S*3.9,9.5,1.,8.1,3.2,5.1,Glass);
        Feature(S*4.,10.7,2.,5.,.97,.65,Zinc);
        Part(Head+Face.RotateVector(FVector(S*8.,5.5,1.2)),{1.,10.,1.3},Ink,Face);
    }
    Feature(0.,9.6,1.,4.5,2.5,1.5,Ink);
    Feature(0.,10.1,-1.7,3.7,4.7,5.3,Skin);
    Feature(0.,-.5,5.,21.3,22.2,5.,KneePad);
    Feature(0.,-.7,8.,22.7,24.,15.8,Gold);
    Feature(0.,2.2,5.9,24.5,31.,2.3,Gold);
    Feature(0.,-.9,13.,5.,20.,6.3,HiViz);
}
