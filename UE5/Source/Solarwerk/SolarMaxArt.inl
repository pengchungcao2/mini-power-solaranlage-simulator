// AE111 and A17E2. Local cm: -X towards the viewer, +Y to the right.
// The lab, the inspection carton and the yard share the same shell and
// terminal datums. No power or PV contacts on the expansion module.
// https://support.ankersolix.com/s/articlemanual?pn=AE111
// https://support.ankersolix.com/s/articlemanual?pn=A17E2
static double SolarMaxHeight(bool AC,int Packs=0)
{
    return solar::maxbank::height(AC,Packs);
}

static FVector SolarMaxACPort(bool AC,int Packs=0)
{
    return solarpaint::P(solar::maxbank::ac(AC,Packs));
}

// The manufacturer shows rear angle brackets above the relevant BP7000
// and retaining screws on both cheeks (AE111 / A17E2, installation §5).
// The game rack supplies the backing plane away from a wall. It is an
// illustration, not a load rating or a substitute for a site assessment.
void SolarMaxSupport(FVector Bottom,FQuat Q,bool AC,int Packs,bool Wall=false,
                     double FootHeight=0.,bool Fixed=true)
{
    using namespace solar::maxbank;
    constexpr int Rail=0x5c636b,Steel=0x969da4,Edge=0xc4c8ca,Bolt=0x4b535c;
    const double Front=postFront(AC,Packs),Top=postHeight(Packs);
    auto At=[&](double X,double Y,double Z){return Bottom+Q.RotateVector({X,Y,Z});};
    auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Tone){
        Part(At(X,Y,Z),{D,W,H},Tone,Q);
    };
    for(double S:{-1.,1.}){
        const double Y=S*postY;
        Block((Front+postBack)*.5,Y,(Top-FootHeight)*.5,postBack-Front,3.8,Top+FootHeight,Rail);
        Block(19.2,Y,.17-FootHeight,3.4,5.2,.34,Steel);
        if(!Wall){
            // A gusset at each foot ties the uprights into the level tray.
            Beam(At(17.92,Y,.33-FootHeight),At(Front,Y,6.2),.73,Steel);
            for(double L:{-1.,1.})Beam(At(18.45,Y+L*1.8,.34-FootHeight),
                At(18.45,Y+L*1.8,.57-FootHeight),.75,Bolt,true);
        }
        if(!Fixed)continue;
        // The hole is on the narrow ledge directly behind the carrying
        // handle. The angle blade clears the feet of the next enclosure.
        for(int I=0;I<supportRows(Packs);++I){
            const int Layer=supportLayer(Packs,I);
            const double Z=supportZ(Layer);
            const double Split=Layer?packDepth-depth(AC)*.5-7.8:depth(AC)*.5-9.8;
            const double Start=Split+.15;
            Block((Start+Front)*.5,Y,Z+.01,Front-Start,2.9,.22,Steel);
            Block(Front-.11,Y,Z+4.,.22,2.9,8.,Steel);
            Block(Front-.23,Y,Z+4.8,.035,1.,4.9,Bolt);
            Beam(At(Front-.23,Y,Z+6.5),At(Front-.52,Y,Z+6.5),1.22,Edge,true);
            Beam(At(Front-.52,Y,Z+6.5),At(Front-.70,Y,Z+6.5),.76,Bolt,true);
            Beam(At(Split+1.,Y,Z+.12),At(Split+1.,Y,Z+.38),.88,Bolt,true);
        }
        for(int I=1;I<=Packs;++I){
            const double X=packDepth-depth(AC)*.5-8.1,Z=I*pitch;
            Block(X,S*33.59,Z,1.28,.18,5.7,Rail);
            for(double H:{-2.3,2.1})
                Beam(At(X,S*33.68,Z+H),At(X,S*33.9,Z+H),.83,Edge,true);
        }
    }
    if(!Wall)Block((Front+postBack)*.5,0.,Top-1.1,postBack-Front,2.*postY-3.8,2.2,Rail);
}

void SolarMaxCase(FVector Bottom,FQuat Q,double D,double H,bool Pack)
{
    const double Rear=D*.5,Front=-Rear+(Pack?0.:2.);
    const double Split=Rear-(Pack?7.8:9.8),Span=Split-Front,Mid=(Front+Split)*.5;
    const double Slot=H-(Pack?6.6:9.1);
    constexpr int Shell=0x5c5b5e,Edge=0x414044,Seal=0x17181c;
    auto At=[&](double X,double Y,double Z){return Bottom+Q.RotateVector({X,Y,Z});};
    auto Block=[&](double X,double Y,double Z,double A,double B,double C,int Ink){
        Part(At(X,Y,Z),{A,B,C},Ink,Q);
    };
    // Two recessed handholds, with the cap bridging the slot.
    const double Deck=H-.04;
    Block(Mid,0.,(Deck+.5)*.5,Span,63.4,Deck-.5,Shell);
    Block(Split+.8,0.,(H+.5)*.5,1.8,66.8,H-.7,Edge);
    Block(Split+2.1,0.,(H+.5)*.5,1.8,59.6,H-2.2,Seal);
    const int Ribs=Pack?27:33;
    for(int I=0;I<Ribs;++I)
        Block((Rear+Split+2.6)*.5,(I+.5-Ribs*.5)*59.5/Ribs,(H+.5)*.5,Rear-Split-2.6,.33,H-3.1,0x37373b);
    for(double S:{-1.,1.}){
        // Front-aligned feet sit on the same pair of runners for any head
        // or pack depth. The cooling fins behind the pack do not carry it.
        for(double Inset:{5.2,18.2})Block(-Rear+Inset,S*29.2,.25,3.1,4.1,.5,Seal);
        Block(Mid,S*32.5,(Slot+.5)*.5,Span,2.,Slot-.5,Shell);
        Block(Mid,S*32.5,(Slot+4.2+H)*.5,Span,2.,H-Slot-4.2,Shell);
        for(double X:{Front+.2,Split-.2})Block(X,S*32.5,Slot+2.1,.4,2.,4.2,Shell);
        Block(Mid,S*31.7,Slot+2.1,Span-.5,.2,4.2,Seal);
        Block(Mid,S*32.5,Slot+.1,Span-.6,1.8,.2,0x737277);
        Block(Mid,S*29.2,H-.02,Span-.5,4.6,.04,0x23252a);
        Block((Rear+Split)*.5,S*31.5,(H+.5)*.5,Rear-Split,4.,H-2.6,Edge);
        Block((Rear+Split)*.5,S*33.55,(H+.5)*.5,Rear-Split-.8,.1,H-4.4,0x343539);
        for(double Z:{2.1,H*.48,H-2.3})
            Beam(At(Split-.3,S*33.42,Z),At(Split-.3,S*33.62,Z),.47,0x96979a,true);
    }
}

void SolarMaxPack(FVector Bottom,FQuat Q,bool /*On*/,bool Exposed=false)
{
    constexpr double D=solar::maxbank::packDepth,H=solar::maxbank::pitch;
    SolarMaxCase(Bottom,Q,D,H,true);
    auto At=[&](double X,double Y,double Z){return Bottom+Q.RotateVector({X,Y,Z});};
    Part(At(-D*.5,0.,(H+.5)*.5),{.10,67.,H-.54},0x616064,Q);
    DeviceLettering(At,"ANKER SOLIX",-D*.5-.09,0.,2.3,.68,0.,0xe1e2e4);
    Beam(At(10.4,33.6,H-5.8),At(10.4,33.77,H-5.8),4.,0x23252a,true);
    Beam(At(10.4,33.77,H-5.8),At(10.4,33.86,H-5.8),3.4,0x414044,true);
    if(!Exposed)return;
    // The topmost loose battery still has its covered battery contact.
    // Once seated, that contact nests inside the module above.
    for(double S:{-1.,1.}){
        Part(At(-4.4,S*22.8,H+.02),{16.2,5.9,.12},0x414044,Q);
        Part(At(-4.4,S*22.8,H+.085),{15.6,5.4,.05},0x717075,Q);
        Part(At(9.8,S*29.2,H+.5),{5.1,2.6,1.},0x96979a,Q);
        Part(At(9.8,S*29.2,H+1.),{4.1,1.7,.1},0x111317,Q);
    }
    Part(At(9.7,-18.2,H+.5),{5.5,7.1,1.2},0x96979a,Q);
    Part(At(9.7,-18.2,H+1.8),{5.1,6.7,1.6},0x23252a,Q);
    Part(At(13.1,-18.2,H+2.1),{2.1,1.3,.8},0x111317,Q);
    Part(At(9.7,-18.2,.36),{5.7,7.4,.34},0x23252a,Q);
    Part(At(9.7,-18.2,.15),{5.1,6.7,.1},0x111317,Q);
}

void SolarMaxUnit(FVector Bottom,FQuat Q,bool AC,bool On,int Packs=0,bool Connected=false)
{
    const double D=solar::maxbank::depth(AC),H=SolarMaxHeight(AC);
    for(int I=0;I<Packs;++I)
        SolarMaxPack(Bottom+Q.RotateVector({solar::maxbank::packOffset(AC),0.,I*solar::maxbank::pitch}),Q,On);
    const auto Head=Bottom+Q.RotateVector({0.,0.,Packs*solar::maxbank::pitch});
    SolarMaxCase(Head,Q,D,H,false);
    auto At=[&](double X,double Y,double Z){return Head+Q.RotateVector({X,Y,Z});};
    auto Block=[&](double X,double Y,double Z,double A,double B,double C,int Ink){
        Part(At(X,Y,Z),{A,B,C},Ink,Q);
    };
    auto Pin=[&](double X,double From,double To,double Z,double Dia,int Ink){
        Beam(At(X,From,Z),At(X,To,Z),Dia,Ink,true);
    };
    constexpr int Seal=0x111317,RubberTrim=0x23252a,SideTone=0x414044;
    constexpr double Low=18.1,High=23.7,Half=23.15,Return=33.5-Half;
    const double Front=-D*.5,Upper=H-High,Lower=Low-.5;
    // The top and bottom lips recede by 20 mm. Keep the infill inside
    // the continuous mitres, including at the four outer corners.
    auto Skin=[&](double Y,double W,double A,double B,bool Top){
        const double Slope=Top?2./Upper:-2./Lower;
        const double Z=(A+B)*.5,X=Front+Slope*(Z-(Top?High:Low));
        Part(At(X,Y,Z),{.17,W,(B-A)*std::hypot(1.,Slope)+.015},Top?0xa9a8ac:0x575659,
             Q*FQuat(FVector::RightVector,std::atan(Slope)));
    };
    Skin(0.,2.*Half,.5,Low,false);
    Skin(0.,2.*Half,High,H,true);
    Block(Front,0.,(High+Low)*.5,.19,2.*Half,High-Low,0x0b0c0f);
    const int Light=On?0x68ecef:0x30363b;
    Block(Front-.12,0.,19.4,.08,29.4,.22,Light);
    for(double S:{-1.,1.}){
        constexpr int Count=20;
        // The narrow end pieces sit below the tapered tips of the bevel.
        auto Infill=[&](double U,double W){
            const double Y=S*(Half+Return*U),A=Low-Lower*U,B=High+Upper*U;
            Skin(Y,W+.005,.5,A,false);
            Skin(Y,W+.005,B,H,true);
            Part(At(Front+2.*U,Y,(A+B)*.5),{.18,W*1.028,B-A+.03},0x79787c,
                 Q*FQuat(FVector::UpVector,-S*std::atan(2./Return)));
        };
        for(int I=1;I<Count-1;++I)Infill((I+.5)/Count,Return/Count);
        for(double End:{0.,1.})for(int I=0;I<4;++I)
            Infill(End+(1.-2.*End)*(I+.5)/(4.*Count),Return/(4.*Count));
        for(bool Top:{false,true}){
            const double Sign=Top?1.:-1.,Rise=Top?Upper:Lower;
            // One uninterrupted bevel per fold. Its visible edges follow
            // the two inclined planes rather than the ends of the infill.
            // Width covers one projected infill step plus edge clearance.
            const FVector Along(2.,S*Return,Sign*Rise);
            const FVector Normal(-1.,S/Return,Sign/Rise);
            const double Width=Return*Rise/(Count*std::hypot(Return,Rise))+.055;
            const double Taper=std::max(Rise/Return,Return/Rise);
            const auto Axis=Q*FRotationMatrix::MakeFromXZ(Along,Normal).ToQuat();
            const double Start=Top?High:Low;
            const auto Center=At(Front+1.-.104,S*(Half+Return*.5),Start+Sign*Rise*.5);
            Part(Center,{Along.Size()-Width*Taper-.02,Width,.058},0x79787c,Axis);
            Part(Center,{Along.Size()-.16*Taper-.02,.16,.075},0x97969a,Axis);
        }
        Beam(At(Front-.1,S*19.5,20.9),At(Front-.21,S*19.5,20.9),1.25,SideTone,true);
        Beam(At(Front-.21,S*19.5,20.9),At(Front-.25,S*19.5,20.9),.61,Light,true);
        for(int I=0;I<3;++I)Block(Front-.13,S*(3.5+I*.4),21.2,.09,.18,1.8-I*.3,Light);
    }
    // Never hard-code a charge percentage. The two status groups dim
    // with the display when the appliance is in its shipping carton.
    for(double Y:{-1.6,-.6,.6,1.6})Block(Front-.14,Y,21.2,.09,.64,1.25,Light);
    const double Brand=AC?30.7:29.7;
    DeviceLettering(At,"ANKER",Front+2.*(Brand-High)/Upper-.14,0.,Brand,2.1,2./Upper,0xf2f2f2);
    if(AC)DeviceLettering(At,"S O L I X",Front+2.*(28.5-High)/Upper-.14,0.,28.5,1.08,2./Upper,0xf1f1f1);
    DeviceLettering(At,AC?"SOLARBANK MAX AC":"SOLARBANK MAX",Front+2.*(Low-3.3)/Lower-.14,0.,3.3,.67,-2./Lower,0xcacacc);

    // From the top: grid inlet, covered COM, load socket, pressure relief.
    const auto Grid=SolarMaxACPort(AC);
    const double X=Grid.X;
    Block(X,33.8,Grid.Z,4.4,.5,4.3,RubberTrim);
    Pin(X,34.,Grid.Y-.6,Grid.Z,3.8,Seal);
    Pin(X,Grid.Y-.6,Grid.Y-.2,Grid.Z,4.,SideTone);
    Pin(X,Grid.Y-.2,Grid.Y,Grid.Z,3.,Seal);
    if(!AC && Connected){
        // AE111 uses the professional connection. Only its local end is
        // visible, from the grid inlet to the grommet on the level tray.
        // Keep the turn outside the socket covers and right retaining post.
        constexpr int Jacket=0x242a30;
        const double Y=Grid.Y,Z=Grid.Z;
        Pin(X,Y,Y+2.6,Z,3.14,RubberTrim);
        Pin(X,Y+1.7,Y+2.2,Z,3.26,SideTone);
        Pin(X,Y+2.6,Y+3.3,Z,2.,Seal);
        // PV8 crosses behind the right cheek at X=20.5 on tall wall
        // stacks. Turn into the channel beside the post before descending.
        constexpr double JacketX=18.5;
        const auto Bend=At(JacketX,37.,Z-3.);
        const auto Drop=At(JacketX,31.5,Z-11.);
        UpgradeLead(At(X,Y+3.3,Z),At(X,Y+8.,Z),At(JacketX,43.,Z),Bend,1.14,Jacket);
        UpgradeLead(Bend,At(JacketX,33.,Z-5.),At(JacketX,31.5,Z-7.),Drop,1.14,Jacket);
        const auto Foot=Bottom+Q.RotateVector({JacketX,31.5,0.});
        const auto Up=Q.GetAxisZ();
        Beam(Drop,Foot+Up*.65,1.14,Jacket,true);
        Beam(Foot,Foot+Up*.75,2.1,Seal,true);
        for(int I=0;I<=Packs;++I){
            const double Level=5.-I*solar::maxbank::pitch;
            Beam(At(20.64,28.4,Level),At(JacketX,31.5,Level),.72,0x969da4,true);
            Beam(At(JacketX,31.5,Level-.56),At(JacketX,31.5,Level+.56),1.82,RubberTrim,true);
        }
    }
    for(double Z:{24.3,17.4}){
        const double Span=Z>20.?3.9:5.4;
        Block(X,34.1,Z,Span,1.1,Span,RubberTrim);
        Block(X,34.7,Z,Span-.4,.4,Span-.4,Seal);
        Block(X,35.,Z+Span*.36,Span*.78,.3,.6,SideTone);
    }
    Pin(X,33.6,33.8,9.1,5.,Seal);
    Pin(X,33.8,33.93,9.1,4.2,SideTone);
    for(double S:{-1.,1.})Pin(X+S*.7,33.6,34.,2.9,.8,0x96979a);
    Pin(X,-33.6,-33.8,6.8,1.6,Seal);
    if(AC)return;
    for(int I=0;I<solar::maxbank::mppts;++I){
        const auto Socket=solar::maxbank::pv(I);
        for(double S:{-1.,1.}){
            const double U=Socket.x+S*solar::maxbank::pvSpread;
            Pin(U,-33.6,Socket.y+.48,Socket.z,2.2,SideTone);
            Pin(U,Socket.y+.48,Socket.y+.30,Socket.z,1.9,S<0.?0xb44435:0x858d94);
            Pin(U,Socket.y+.30,Socket.y+.05,Socket.z,1.78,RubberTrim);
            Pin(U,Socket.y+.05,Socket.y,Socket.z,1.12,Seal);
        }
    }
    Pin(X,-33.6,-34.45,15.3,3.8,RubberTrim);
    Block(X,-34.8,15.3,1.1,1.,3.6,Seal);
}
