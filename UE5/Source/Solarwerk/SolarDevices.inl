// Local frame shared by the inspection shot and the installed modules.
// The extra modules are visual envelopes, not real mounting instructions.
static double UpgradePitch(int Pack)
{
    return solar::packPitch(Pack);
}
static double UpgradeStack(const solar::Build& B,int Station)
{
    return solar::routing::pvStackRise(B,Station);
}
static double UpgradePackX(int Unit,int Pack)
{
    // Front edges remain flush even when the stores have different depths.
    if(Pack==solar::bp7000Pack)return solar::maxbank::packOffset(Unit!=solar::solarbankMaxUnit);
    if(Pack==5)return -16.9+13.35;
    if(Pack==solar::Sun500::pack)return solar::Sun500::packOffset;
    if(Pack==solar::Flow2400::pack)return solar::Flow2400::packOffset;
    if(Pack==1 || Pack==2)return (Unit==4?-17.55:-15.25)+(Pack==1?11.65:12.7);
    return -2.;
}
// An enclosed two-level cable tray shared by the retrofitted towers.
// The back edge clears the uprights and the top fits under the lowest
// shelf. The workshop uses a deeper, removable support behind its skids.
static constexpr double TrunkX=18.25;
void UpgradeTrunk(FVector Origin,FQuat Q,double Low,double High,bool Wall,bool Service)
{
    using namespace solarpaint;
    const double X=Service?25.:TrunkX,Width=High-Low,Mid=(High+Low)*.5;
    auto Plate=[&](double A,double B,double C,FVector Size,int Ink){
        Part(Origin+Q.RotateVector({A,B,C}),Size,Ink,Q);
    };
    Plate(X,Mid,4.52,{4.6,Width,2.94},Dark);
    Plate(X-.06,Mid,5.92,{4.85,Width+.36,.44},Zinc);
    Plate(X-2.37,Mid,5.49,{.28,Width,.51},Alloy);
    Plate(X-2.37,Mid,3.35,{.2,Width,.44},Iron);
    const int N=std::max(1,int(std::ceil(Width/55.)));
    for(int I=0;I<=N;++I){
        const double Y=Low+1.+(Width-2.)*I/N;
        if(Wall)Plate(22.5,Y,4.5,{4.1,3.2,3.1},Iron);
        else{
            Plate(X,Y,1.58,{4.3,4.,3.16},Graphite);
            Plate(X,Y,.42,{6.5,6.3,.84},Rubber);
        }
        Plate(X,Y,4.64,{5.35,1.64,3.42},Iron);
        Plate(X,Y,6.38,{.81,.81,.19},Alloy);
    }
}

// Short, supported open sections at both ends of a continuous tray.
// Long lateral runs inside its cover need no exposed geometry.
void UpgradeDrop(FVector Start,FVector End,FQuat Q,double Diameter,int Ink)
{
    using namespace solarpaint;
    const auto Delta=End-Start;
    const double Length=Delta.Size();
    if(Length<.05)return;
    Beam(Start,End,Diameter,Ink,true);
    const auto Axis=Delta/Length;
    const auto X=Q.RotateVector(FVector::ForwardVector);
    const int Clips=int(Length/32.);
    for(int I=0;I<Clips;++I){
        const auto Seat=FMath::Lerp(Start,End,(I+1.)/(Clips+1.));
        Beam(Seat-Axis*.67,Seat+Axis*.67,Diameter+.52,Iron,true);
        Part(Seat+X*1.14,{1.9,1.6,1.18},Iron,Q);
    }
    Beam(End-Axis*1.26,End+Axis*.19,Diameter+.93,Rim,true);
}
void UpgradePlinth(FVector Center,FQuat Q,int Station)
{
    using namespace solarpaint;
    auto Plate=[&](double X,double Y,double Z,FVector Size,int Ink){
        Part(Center+Q.RotateVector({X,Y,Z}),Size,Ink,Q);
    };
    // Rolled edges, inset isolator pads and a tag matching the socket ferrule.
    Plate(-2.,0.,-.5,{35.,56.,1.},Zinc);
    Plate(-19.39,0.,-1.42,{.7,56.,2.8},Dark);
    Plate(-19.76,0.,-.33,{.28,56.,.54},Alloy);
    Plate(-19.81,-18.,-1.58,{.27,10.,1.92},UpgradeBand(Station));
    for(int N=0;N<=Station;++N)
        Plate(-20.,-18.+1.72*(N-.5*Station),-1.62,{.18,.79,1.26},Rim);
    for(double S:{-1.,1.}){
        Plate(-2.,S*27.65,-1.31,{34.8,.75,2.5},Iron);
        for(double K:{-1.,1.}){
            const auto Stud=Center+Q.RotateVector({-2.+K*13.,S*25.55,0.});
            Beam(Stud,Stud+Q.RotateVector({0.,0.,.39}),1.37,Iron,true);
        }
    }
}
// STREAM 5000 and its store share the same side rails and silver door.
// The recess is open below the solid handle. Only the head carries glass.
// Local seat of the grid or parallel plug. The Ultra's ports straddle the
// two loads at one height. The 5000 has a single grid/gateway connector.
static FVector StreamSocket(int Id,bool Parallel=false)
{
    return Id==7?FVector(12.50,Parallel?8.52:-8.52,40.70):FVector(13.78,10.,45.13);
}
void StreamShell(FVector Bottom,FQuat Q,bool Extension)
{
    using namespace solarpaint;
    const double H=Extension?51.9:48.9,D=Extension?26.7:29.8;
    const double Front=-16.9,Rear=Front+D,X=Front+D*.5;
    const double Face=H-(Extension?.32:6.5);
    constexpr int CaseTone=0x323538;
    auto Plate=[&](double A,double B,double C,double L,double W,double T,int Ink){
        Part(Bottom+Q.RotateVector({A,B,C}),{L,W,T},Ink,Q);
    };
    Plate(X+.4,0.,(H-6.3)*.5,D-3.1,29.5,H-6.3,CaseTone);
    Plate(X+.4,0.,H-3.15,D-3.1,24.3,6.3,0x414448);
    Plate(X+.4,0.,H-1.,D-3.1,29.5,2.,CaseTone);
    Plate(Rear-1.,0.,H*.5,.92,27.7,H-1.1,Graphite);
    const double Shoulder=(D-3.1-14.4)*.5;
    for(double S:{-1.,1.}){
        Plate(X+.4,S*12.18,H-4.1,14.4,.15,4.2,Graphite);
        for(double K:{-1.,1.})
            Plate(X+.4+K*(7.2+Shoulder*.5),S*13.45,H-4.15,Shoulder,2.6,4.3,CaseTone);
        Plate(Front+1.57,S*14.20,Face*.5,1.42,.84,Face-.55,Iron);
        // A rolled return on the silver door, then a rubber shadow gap.
        Beam(Bottom+Q.RotateVector({Front+.83,S*13.85,.29}),
             Bottom+Q.RotateVector({Front+.83,S*13.85,Face-.29}),1.66,0xafb4b8,true);
        Plate(Front+2.35,S*14.64,Face*.5,.34,.21,Face-.19,Graphite);
    }
    Plate(Front+1.15,0.,Face*.5,2.3,27.78,Face,0xafb4b8);
    for(double S:{-1.,1.}){
        Plate(X+.4,14.70*S,H-2.02,14.32,.16,.28,Iron);
        Plate(X+.4,13.49*S,H-2.18,13.84,2.43,.31,Graphite);
        Plate(X+.4,13.36*S,H-6.28,14.26,2.62,.27,Iron);
        Plate(X+.4,14.71*S,.64,D-4.1,.19,.64,Graphite);
        Plate(X+.4,13.95*S,H-.18,D-3.19,.66,.42,CaseTone);
    }
    Plate(Front+.05,0.,.32,.19,27.8,.56,Graphite);
    Plate(X+.4,0.,H-.06,D-3.31,26.8,.18,Extension?Graphite:0x414448);
    if(Extension){
        for(double S:{-1.,1.}){
            Plate(X-.6,10.9*S,H-.05,19.7,3.8,.14,0x414448);
            for(double K:{-1.,1.})Plate(X-.6+K*8.7,10.9*S,H,1.2,3.2,.08,Graphite);
        }
        for(int I=-9;I<=9;++I){
            Plate(Rear-.38,I*1.39,16.1,.76,.35,21.8,Iron);
            Plate(Rear-.38,I*1.39,38.9,.76,.35,I<-6?19.9:21.8,Iron);
        }
        Plate(Rear-2.18,-11.1,H-1.51,4.2,5.6,2.9,Graphite);
        Plate(Rear-2.1,-11.1,H-.08,3.3,4.6,.18,0x414448);
        return;
    }
    // A continuous canted display above the brushed metal door.
    const double Rake=std::atan2(1.9,6.5);
    Part(Bottom+Q.RotateVector({Front+1.11,0.,Face+3.25}),
        {.39,28.5,std::hypot(1.9,6.5)},0x65696e,Q*FQuat(FVector::RightVector,Rake));
    Plate(Front+.09,0.,Face-.04,.36,28.71,.23,Graphite);
    for(double S:{-1.,1.})
        Part(Bottom+Q.RotateVector({Front+1.29,S*14.35,Face+3.25}),
             {.68,.42,std::hypot(1.9,6.5)},CaseTone,Q*FQuat(FVector::RightVector,Rake));
    for(int I=-9;I<=9;++I){
        Plate(Rear-.38,I*1.39,21.8,.76,.35,11.1,Iron);
        Plate(Rear-.38,I*1.39,33.9,.76,.35,11.9,Iron);
        if(I<5)Plate(Rear-.38,I*1.39,43.7,.76,.35,7.7,Iron);
    }
    Plate(Rear-1.2,-11.1,1.8,2.4,5.7,3.2,Graphite);
    Plate(Rear-2.2,-11.1,.31,3.9,5.1,.42,0x272b31);
}
void UpgradeModule(FVector Bottom,FQuat Q,int Pack,bool On,bool Exposed=false)
{
    using namespace solarpaint;
    const double H=UpgradePitch(Pack);
    if(H<=0.) return;
    if(Pack==solar::bp7000Pack){
        SolarMaxPack(Bottom,Q,On,Exposed);
        return;
    }
    if(Pack==solar::venusDPack){
        // MST-E2.5ST-D, 480 x 320 x 202 mm. The tongue nests in the
        // next case, and the same recessed handles appear on each tier.
        auto At=[&](double X,double Y,double Z){return Bottom+Q.RotateVector({X,Y,Z});};
        const FQuat& Rot=Q;
        #include "SolarEnclosureParts.inl"
        (void)Cap;
        Case(0.,0.,H*.5,32.,48.,H-.38,1.14,0x55575c);
        Block(0.,0.,.11,30.,46.,.22,0x111318);
        Block(0.,0.,H-.11,30.,46.,.22,0x111318);
        for(double K:{-1.,1.}){
            Block(0.,K*24.,H*.6,12.,.24,2.4,Iron);
            Block(0.,K*24.15,H*.6,10.,.15,1.65,0x111318);
        }
        if(Exposed){
            Block(6.,0.,H+.13,7.8,11.,.26,0x35383e);
            Block(6.,0.,H+.29,4.4,7.8,.12,0x111318);
            for(double K:{-1.,1.})Block(6.,K*2.35,H+.41,2.,.67,.12,0x9ea0a6);
        }
        return;
    }
    if(Pack==9){
        ACStoreUnit(1,Bottom,Q,On,0,true);
        return;
    }
    if(Pack==5){
        StreamShell(Bottom+Q.RotateVector({3.55,0.,0.}),Q,true);
        return;
    }
    const bool HB=Pack==4, AB=Pack==3, BP=Pack==1 || Pack==2;
    const double W=HB?52.:AB?39.2:BP?46.:45.3,D=HB?19.9:AB?26.6:Pack==1?23.3:25.4;
    const int Tone=HB?0xb4bdc6:AB?0xa8aab0:Pack==2?0x71777d:(Pack==0 || Pack==1)?0x62656a:0x626568;
    auto At=[&](double X,double Y,double Z){return Bottom+Q.RotateVector(FVector(X,Y,Z));};
    auto Plate=[&](double X,double Y,double Z,double A,double L,double C,int Ink){
        Part(At(X,Y,Z),{A,L,C},Ink,Q);
    };
    if(Pack==solar::Sun500::pack || Pack==solar::Flow2400::pack){
        const bool WhiteCase=Pack==solar::Sun500::pack;
        const double Width=WhiteCase?solar::Sun500::width:solar::Flow2400::width;
        const double Depth=WhiteCase?solar::Sun500::packDepth:solar::Flow2400::packDepth;
        const int Shell=WhiteCase?0xd9dcde:0x9ca4ae;
        Plate(0.,0.,H*.5,Depth-1.6,Width,H-.63,Shell);
        Plate(0.,0.,H*.5,Depth,Width-1.6,H-.63,Shell);
        Plate(0.,0.,H-.16,Depth-1.5,Width-1.5,.32,Graphite);
        Plate(0.,0.,.16,Depth-1.6,Width-1.6,.32,Dark);
        for(double S:{-1.,1.}){
            for(double K:{-1.,1.}){
                const double X=K*(Depth*.5-.8),Y=S*(Width*.5-.8);
                Beam(At(X,Y,.32),At(X,Y,H-.32),1.6,Shell,true);
            }
            if(WhiteCase){
                Plate(0.,S*(Width*.5+.035),H-4.9,13.,.11,3.8,Iron);
                Plate(0.,S*(Width*.5+.105),H-3.65,13.4,.15,1.52,Alloy);
                for(double Z:{2.2,H-2.3})
                    Beam(At(Depth*.5-1.1,S*Width*.5,Z),At(Depth*.5-1.1,S*(Width*.5+.15),Z),.52,Iron,true);
            }else{
                for(double K:{-1.,1.})Plate(K*5.7,S*(Width*.5+1.7),H-2.54,2.1,3.4,1.7,0x249b8d);
                Plate(0.,S*(Width*.5+2.9),H-2.54,12.3,1.,1.7,0x249b8d);
                Plate(0.,S*(Width*.5+3.32),H-2.54,9.4,.17,.54,Graphite);
            }
        }
        if(WhiteCase){
            // The B500's four indicators and four segments differ from the
            // six indicators on its head. Only the free top plug is visible.
            const double Face=-Depth*.5-.07;
            for(int K=0;K<4;++K){
                Plate(Face,(K-1.5)*3.6,H*.695,.16,3.2,.3,On?0x43c3fb:0x426375);
                Beam(At(Face,(K-1.5)*2.8,H*.695-2.3),At(Face-.1,(K-1.5)*2.8,H*.695-2.3),.52,Iron,true);
            }
            DeviceLettering(At,"SUN",Face-.05,-.8,5.2,1.15,0.,Graphite);
            DeviceLettering(At,"ENERGY XT",Face-.05,0.,3.5,1.19,0.,Graphite);
            Plate(8.1,-14.2,.015,7.5,13.,.08,Graphite);
            Plate(8.1,-14.2,-.035,3.3,9.1,.07,Dark);
            if(Exposed){
                Plate(0.,0.,H+.1,Depth-2.9,Width-10.8,.3,Alloy);
                Plate(8.1,-14.2,H+1.9,6.,12.1,4.,Iron);
                Plate(8.1,-14.2,H+3.8,5.1,11.2,.4,Graphite);
                Plate(8.1,-14.2,H+4.,3.6,9.3,.3,Dark);
            }
        }else{
            DeviceLettering(At,"AB3000L",-Depth*.5-.06,0.,H*.105,.78,0.,White);
            if(Exposed){
                Plate(0.,11.18,H+.32,4.8,4.8,1.03,Graphite);
                Beam(At(0.,11.18,H+.64),At(0.,11.18,H+1.3),3.8,Dark,true);
            }
        }
        return;
    }
    if(BP){
        // The Anker stores have a plain metal face with a low nameplate,
        // two recessed grip slots and no front display or status lights.
        Plate(0.,0.,H*.5,D,W-5.,H-.35,Tone);
        Plate(-D*.5+.65,0.,H*.5,1.34,W-.36,H-.41,Pack==1?0x606268:0x72757a);
        Plate(-D*.5+.24,0.,H-.25,.57,W-.65,.48,0x35383d);
        Plate(-D*.5+.24,0.,.29,.61,W-.65,.42,0x47494e);
        Plate(0.,0.,H-.18,D-.24,W-.22,.36,Graphite);
        Plate(0.,0.,.12,D-.53,W-.61,.24,Dark);
        for(double S:{-1.,1.}){
            Plate(-D*.5+.18,S*22.48,H*.5,.46,.39,H-.83,Pack==1?0x515459:0x5b5e63);
            Plate(0.,21.75*S,(H-6.9)*.5, D-.35,2.5,H-7.15,0x46494e);
            Plate(0.,21.75*S,H-1.08,D-.35,2.5,1.66,0x515459);
            Plate(0.,20.55*S,H-4.5,D-.4,.2,5.3,Graphite);
            for(double K:{-1.,1.})
                Plate((D*.5-1.1)*K,21.75*S,H-4.4,1.84,2.34,5.3,0x46494e);
            Plate(0.,19.8*S,H-.08,D*.69,1.85,.19,Rim);
        }
        DeviceLettering(At,"ANKER SOLIX",-D*.5-.09,0.,1.4,.70,0.,Alloy);
        if(Exposed){
            auto Lid=[&](double X,double Y,double Z){return At(Z,Y,H+.06-X);};
            DeviceLettering(Lid,"ANKER",0.,0.,1.3,2.4,0.,Dark);
            DeviceLettering(Lid,"S O L I X",0.,0.,-1.4,1.35,0.,Dark);
            const double Rise=Pack==1?2.75:1.25;
            Plate(D*.35,-12.79,H+Rise*.412,3.9,6.6,Rise*.94,Iron);
            Plate(D*.35,-12.79,H+Rise*.9,3.3,6.1,Rise*.2,Dark);
        }
        return;
    }
    if(AB){
        // The AB2000L width includes both grab handles. Installed height
        // excludes the plug that nests in the unit above.
        constexpr double Body=32.6;
        Plate(0.,0.,H*.5,D,Body,H-.64,Tone);
        Plate(0.,0.,H-.27,D-.9,Body-.56,.54,Graphite);
        Plate(0.,0.,.22,D-1.6,Body-.72,.44,Dark);
        for(double Side:{-1.,1.}){
            for(double X:{-4.97,4.97})
                Plate(X,Side*(W+Body)*.25,H-2.1,1.9,(W-Body)*.5,2.1,0x249b8d);
            Plate(0.,Side*(W*.5-.4),H-2.1,10.94,.8,2.1,0x249b8d);
        }
        for(double Level:{.253,.685})Plate(-D*.5-.05,0.,H*Level,.1,Body-1.1,.15,Alloy);
        DeviceLettering(At,"ZENDURE",-D*.5-.1,0.,H*.413,1.03,0.,White);
        DeviceLettering(At,"AB2000L",-D*.5-.1,0.,H*.123,.68,0.,White);
        if(Exposed){
            Plate(0.,11.9,H+.5,4.5,4.5,1.2,Graphite);
            Beam(At(0.,11.9,H+.9),At(0.,11.9,H+1.3),3.4,Dark,true);
        }
        return;
    }
    if(HB){
        Plate(.14,0.,H*.5,D-.28,51.42,H-.36,Graphite);
        Plate(-9.7,0.,H*.5,.36,51.66,H-.72,0xb4bdc6);
        DeviceLettering(At,"HOYMILES",-9.9,-18.7,2.36,.91,0.,0xe9ebed);
        Plate(0.,0.,H-.13,D-1.6,49.8,.26,Iron);
        Plate(0.,0.,.13,D-1.6,49.8,.26,Dark);
        for(double S:{-1.,1.})for(int J=-7;J<=7;++J)
            Plate(J*1.16,25.81*S,H*.5,.38,.38,H-1.82,Graphite);
        Beam(At(0.,25.95,H-3.4),At(0.,26.45,H-3.4),3.81,Iron,true);
        Beam(At(0.,26.45,H-3.4),At(0.,26.84,H-3.4),2.37,Graphite,true);
        Plate(0.,-18.8,.03,7.1,5.3,.12,Graphite);
        if(Exposed){
            for(int J=-6;J<=6;J++)Plate(J*1.4,3.4,H-.04,.6,42.,.12,Graphite);
            Plate(0.,-18.8,H-.05,8.3,5.5,.1,Alloy);
            Plate(0.,-18.8,H+.02,5.5,3.9,.05,Graphite);
            for(double S:{-1.,1.})Beam(At(S*1.3,-18.8,H),At(S*1.3,-18.8,H+.08),1.4,Dark,true);
        }
        return;
    }
    Plate(0.,0.,H*.5,D,W-2.6,H-.64,Tone);
    Plate(0.,0.,H*.5,D-2.6,W,H-.64,Tone);
    Plate(0.,0.,H-.27,D-.9,W-1.6,.54,Graphite);
    Plate(0.,0.,.22,D-1.6,W-2.,.44,Dark);
    for(double S:{-1.,1.})
    {
        for(double K:{-1.,1.})
            Beam(At(K*(D*.5-1.3),S*(W*.5-1.3),.32),At(K*(D*.5-1.3),S*(W*.5-1.3),H-.32),2.6,Tone,true);
        Plate(0.,S*W*.5,H-3.25,D*.46,.68,3.8,Graphite);
        Plate(0.,S*(W*.5+.35),H-2.37,D*.36,.19,.52,Iron);
        for(int I=0;I<5;++I)
            Plate(3.+I*.86,S*W*.5,H*.37,.38,.28,H*.36,Dark);
    }
    const double Front=-D*.5;
    Plate(Front-.06,0.,H*.71,.23,W-.8,.17,Dark);
    Plate(Front-.11,0.,H*.73,.26,9.3,1.63,Graphite);
    for(int I=-2;I<=2;++I)Plate(Front-.29,I*1.35,H*.73,.12,.87,.43,On?0x60dcff:Iron);
    Plate(Front-.09,-W*.32,3.1,.23,5.9,1.84,0xc0c6c7);
    for(int I=0;I<7;++I)Plate(Front-.22,-W*.32-1.88+I*.55,3.2,.09,.18,1.,Dark);
}

struct FUpgradeSample
{
    int Unit;
    FVector Bottom;
    FQuat Rotation=FQuat::Identity;
    bool Powered=false;
    int Station=-1; // negative for a loose head in the service animation
    bool InCarton=false;
};

// Small stencilled model lettering, cut as local strokes on the face.
// 0..8 are a 3x3 grid from the top left. Text also follows sloped covers.
template<class PositionFn>
void DeviceLettering(const PositionFn& At,const char* Word,double X,double Y,double Z,double Size,double Slope,int Tone){
    int Count=0;
    while(Word[Count])++Count;
    for(int I=0;I<Count;I++){
        const char* Path="";
        switch(Word[I]){
            case 'A': Path="611835"; break;
            case 'B': Path="060225586835"; break;
            case 'C': Path="200668"; break;
            case 'D': Path="0601155868"; break;
            case 'E': Path="06023568"; break;
            case 'F': Path="060235"; break;
            case 'G': Path="2006688545"; break;
            case 'H': Path="062835"; break;
            case 'I': Path="17"; break;
            case 'J': Path="288663"; break;
            case 'K': Path="063238"; break;
            case 'L': Path="0668"; break;
            case 'M': Path="60044228"; break;
            case 'N': Path="600882"; break;
            case 'O': case '0': Path="02288660"; break;
            case 'P': Path="60022553"; break;
            case 'Q': Path="0228866048"; break;
            case 'R': Path="6002255348"; break;
            case 'S': case '5': Path="2003355886"; break;
            case 'T': Path="0217"; break;
            case 'U': Path="066882"; break;
            case 'V': Path="0772"; break;
            case 'W': Path="06644882"; break;
            case 'X': Path="0826"; break;
            case 'Y': Path="042447"; break;
            case 'Z': case '2': Path="0225533668"; break;
            case '1': Path="3117"; break;
            case '3': Path="02283568"; break;
            case '4': Path="033528"; break;
            case '6': Path="2006688535"; break;
            case '7': Path="0227"; break;
            case '8': Path="0228866035"; break;
            case '9': Path="3002283568"; break;
            case '-': Path="35"; break;
            case '/': Path="26"; break;
            case 'm': Path="63354758"; break;
            case 'z': Path="355668"; break;
            default:break;
        }
        auto Pen=[&](char Ordinal){
            const int N=Ordinal-'0';
            const double DZ=(1-N/3)*.5*Size;
            return At(X+Slope*DZ,Y+Size*((I-.5*(Count-1))*.89+(N%3-1)*.321),Z+DZ);
        };
        for(int K=0;Path[K];K+=2)Beam(Pen(Path[K]),Pen(Path[K+1]),.124*Size,Tone);
    }
}

#include "SolarMaxArt.inl"

// Local centimetres in the movable equipment frame. Stands and harness
// bends are visual details independent of real service clearances.
void Equipment(const solar::Game& G,bool Preview,const FUpgradeSample* Sample=nullptr)
{
    DeviceBody(G.cfg,&G,Preview,Sample);
    const auto Stage=G.upgrade.phase;
    const bool ServicingAC=(G.upgrade.offer.extendAC() || G.upgrade.offer.addAC()) &&
        Stage>=solar::UpgradePhase::Isolate && Stage<solar::UpgradePhase::Done;
    if(!Sample && G.cfg.hasACStore() && !ServicingAC) ACStoreInstalled(G.cfg,Preview || G.live());
}
// Enclosure centres relative to the trial stand. Keep the cabinet and
// the corresponding plug in front of the rack and DC service rail.
static constexpr double StackBenchX=-1.6;
static double MixBenchX(const solar::Build& B)
{
    // The existing indoor PV riser approaches from x = -28 cm. Keep the
    // complete rear face of the test cabinet in front of that riser.
    return solar::Build::indoor(B.unitAnchor().face)?-42.5:-18.;
}
void DeviceBody(const solar::Build& B,const solar::Game* G,bool Preview,const FUpgradeSample* Sample,
                int MountedStation=0,bool TrialSource=false)
{
    using namespace solarpaint;
    const int Id=Sample?Sample->Unit:B.stationUnit(MountedStation);
    // Preserve the original microinverter model and HMSTail coordinates.
    // Only the AC cabinet moves. A zero-panel product portrait stays bare.
    const bool TrialCabinet=!Sample && !TrialSource && solar::trialac::connected(B);
    if(TrialCabinet)DeviceBody(B,G,Preview,nullptr,0,true);
    if(!Sample && !MountedStation && B.dualHMS() && (!B.labModel() || TrialSource))
        DeviceBody(B,G,Preview,nullptr,1,TrialSource);
    const auto Face=B.unitAnchor().face;
    const bool DockedMax=!Sample && MountedStation==1 && B.maxDocked();
    const FQuat Rot=Sample?Sample->Rotation:DockedMax?FQuat::Identity:Tilt(B.unitInclination());
    const bool InCarton=Sample && Sample->InCarton;
    const bool Mounted=Face==solar::Face::Facade;
    // An AC retrofit leaves the original microinverter and its bracket intact.
    const bool HasPack=Sample?Id>=0 && Id<solar::deviceCount && solar::batteryWh[Id]>0:
        !TrialSource && !B.hasACStore() && B.storage()>0.;
    const bool Map0=solar::mapSeries::has(Id);
    const bool Sun=Id==20 || Id==21 || Map0;
    const bool NEP=Id==solar::bdm600x;
    const bool SingleHMS=Id==solar::hms400;
    using FOneHMS=solar::routing::HMSOne;
    const bool Hybrid=Sun || (Id>=8 && Id<16), Micro=Id<2 || Id==6 || Id==17 || NEP || SingleHMS;
    const bool Solix=Id==2 || Id==4 || solar::Sun500::supports(Id) || Id==solar::Flow2400::id;
    const bool Ready=Preview || (G && (G->cablePending() || G->step>=solar::Step::Link));
    const bool ShowPack=HasPack && (Preview || (G && G->step>=solar::Step::Unit));
    // A replacement may be shown in a carton before the live system
    // switches over. Its socket count belongs to the new enclosure.
    const int Channels=SingleHMS?1:Micro?(Id==0 || NEP?2:4):Solix || Id==16?4:B.strings();
    // The smoked display uses the same glass as the Mix display.
    // 0x101a22 belongs to the coarse PV laminate on the solar fields.
    constexpr int Carbon=0x1e2025, Seal=0x111318, Screen=0x101217, Silver=0x9ea0a6,
        Steel=0x67696e, SlateGrey=0x55575c, Ice=0x59d5ff, Pearl=0xdedfdc, CableGrey=0x22262b;
    const bool Powered=Sample?Sample->Powered:Preview || (G && G->live());
    if(Id==solar::solarbankMaxUnit){
        // Keep inspection models and carton inserts free of mounting parts.
        if(Sample){
            SolarMaxUnit(Sample->Bottom,Rot,false,Powered);
            return;
        }
        auto Point=[&](double X,double Y,double Z){return P(DockedMax?B.maxDockAt(X,Y,Z):B.unitAt(X,Y,Z));};
        constexpr double Seat=solar::maxbank::base;
        const int Packs=B.stationPacks(MountedStation);
        const double Slope=B.inclination(Face);
        const auto PadQ=Tilt(Slope);
        // Keep the paid rack anchor. The tray reaches the rear uprights,
        // and the load rests on a dedicated wall base or four levelled feet.
        Part(Point(1.,0.,Seat-.51),{40.,72.,1.02},Zinc,Rot);
        for(double S:{-1.,1.}){
            const double Y=S*solar::maxbank::postY;
            Part(Point(1.,Y,.99),{40.,4.,1.98},Dark,Rot);
            if(Mounted){
                Part(Point(22.75,Y,11.),{3.5,6.6,22.},Iron,Rot);
                for(double Offset:{-2.54,2.54})
                    Beam(Point(21.,Y+Offset,7.),Point(20.52,Y+Offset,7.),.96,Zinc,true);
                if(ShowPack){
                    const double H=Seat+solar::maxbank::postHeight(Packs)-2.;
                    Part(Point(22.67,Y,H),{3.34,4.7,4.},Iron,Rot);
                    Part(Point(24.2,Y,H),{.6,6.,5.},Zinc,Rot);
                }
                continue;
            }
            for(double X:{-14.,14.}){
                const double Gap=solar::maxbank::clearance(Slope,X);
                const double Sole=std::min(Gap,.65);
                const auto Center=Point(X,Y,-Gap)+PadQ.GetAxisZ()*(Sole*.5);
                Part(Center,{5.6,4.4,Sole},Rubber,PadQ);
                if(Gap>Sole)Beam(Center,Point(X,Y,.15),2.85,Zinc,true);
                if(Gap>8.)Beam(Center,Point(0.,Y,.33),1.6,Iron);
            }
        }
        if(ShowPack){
            const auto Bottom=Point(0.,0.,Seat);
            SolarMaxSupport(Bottom,Rot,false,Packs,Mounted);
            SolarMaxUnit(Bottom,Rot,false,Powered,Packs,!DockedMax && G && !G->editing && G->live() && G->acProfessional());
        }
        return;
    }
    const int Light=Powered?Ice:0x426375;
    // The E1600 keeps its low shelf under the original HMS lead. Changing
    // the electrical source must not lift the lid through the two MC4s.
    const bool SB1Trial=!Sample && !TrialSource && B.labModel() && std::string_view(B.labModel()->key)=="sb1";
    const double Plinth=SB1Trial?8.:Hybrid?3.:Id==6?3.5:Id==7 || Id==16?8.:Id==4 || Id==5 || solar::Sun500::supports(Id)?14.:18.;
    const double FootZ=HasPack?Plinth+(Id==16?0.:1.65):SingleHMS?FOneHMS::centre-FOneHMS::height*.5:
        NEP?37.1:Id==0?36.6:34.7;
    const int RailStation=Sample?Sample->Station:MountedStation;
    const bool RemoteRack=B.multiPV() && RailStation>0 && !InCarton;
    const double Lift=(!Sample || RemoteRack) && HasPack && !TrialCabinet && !Hybrid && ShowPack?UpgradeStack(B,RailStation):0.;
    const double Offset=TrialCabinet?solar::trialac::offset(B):RemoteRack || MountedStation?B.stationOffset(RailStation):0.;
    bool DrawingRail=false;
    const bool DualMS=TrialCabinet && B.pack==solar::msa2Peer && B.packs==1;
    double CabinetY=0.;
    double Shift=0.;
    auto At=[&](double X,double Y,double Z){
        if(DrawingRail) return P(B.unitAt(X,Offset+Y,Z+Lift));
        if(Sample) return Sample->Bottom+Rot.RotateVector(FVector(X,Y,Z-FootZ));
        return P(B.unitAt(X,Offset+Y+CabinetY,Z+Shift));
    };
    #include "SolarEnclosureParts.inl"
    auto Cord=[&](FVector Start,FVector C1,FVector C2,FVector End,double Size,int Count=8,int Tone=0){
        FVector Prev=Start;
        for(int K=1;K<=Count;K++){
            const double U=double(K)/Count,V=1.-U;
            const auto Point=Start*(V*V*V)+C1*(3.*V*V*U)+C2*(3.*V*U*U)+End*(U*U*U);
            const auto Overhang=(Point-Prev).GetSafeNormal()*(Size*.085);
            Beam(Prev-Overhang,Point+Overhang,Size,Tone?Tone:CableGrey,true);
            Prev=Point;
        }
    };
    auto Socket=[&](int J){return (J-.5*(Channels-1))*9.;};
    auto UsedInput=[&](int J){
        if(Sample && Sample->Station<0) return false;
        for(int I=0;I<B.count;++I)
            if(B.stationFor(I)==RailStation && B.inputFor(I)==J && (!B.groupedPV() || B.lines[I].port<4))
                return true;
        return false;
    };
    auto Jumper=[&](int J,FVector Tail,FVector Guide){
        if(Sample && Sample->Station<0) return;
        const int Station=Sample?Sample->Station:0;
        // Keep the paid terminal IDs. A remote string goes down the back
        // channel and returns from the tray behind its own rail socket.
        for(int I=0;I<B.count;++I)
            if(B.stationFor(I)==Station && B.inputFor(I)==J && (!B.groupedPV() || B.lines[I].port<4)){
                const double Y=solar::routing::socketY(B,B.lines[I].port);
                const double H=63.4+UpgradeStack(B,B.multiPV()?Station:0);
                const auto Bend=P(B.unitAt(B.paired()?18.:15.6,Y,H-5.));
                const auto End=P(B.unitAt(1.,Y,H));
                const auto Up=Rot.RotateVector(FVector::UpVector);
                if(Station && !B.multiPV()){
                    const double DropY=-10.-J*1.8;
                    const auto Seat=Sample->Bottom+Rot.RotateVector({17.5,DropY,-6.95-UpgradeStack(B,Station)});
                    const auto Upper=Seat+Up*std::max(3.,FVector::DotProduct(Tail-Seat,Up)-6.);
                    UpgradeLead(Tail,Guide,Upper+Up*5.,Upper,.96,CableGrey);
                    UpgradeDrop(Upper,Seat,Rot,.96,CableGrey);
                    UpgradeDrop(Bend,P(B.unitAt(18.,Y,6.05)),Rot,.96,CableGrey);
                }
                else Cord(Tail,Guide,Bend-Up*5.,Bend,.96);
                Cord(Bend,Bend+Up*6.,End+Rot.RotateVector({6.,0.,0.}),End,.96,6);
            }
    };
    auto Lead=[&](int J,double X,double Y,double Z,double Reach){
        const double D=Y<0.?-1.:1.;
        const double Exit=Y+D*2.9;
        Beam(At(X,Y,Z),At(X,Y+D*.61,Z),1.85,Seal,true);
        Beam(At(X,Y+D*.55,Z),At(X,Exit,Z),1.29,Carbon,true);
        Beam(At(X,Y+D*1.72,Z),At(X,Y+D*2.09,Z),1.41,Steel,true);
        if(Sample && Sample->Station<0) return;
        if(B.paired()){
            const auto Turn=At(15.66,Exit+D*3.2,Z-1.6);
            for(int I=0;I<B.count;++I)
                if(B.stationFor(I)==(Sample?Sample->Station:0) && B.inputFor(I)==J && (!B.groupedPV() || B.lines[I].port<4))
                    Cord(At(X,Exit,Z),At(X,Exit+D*6.,Z),Turn-Rot.RotateVector({4.,0.,0.}),Turn,.96);
            Jumper(J,Turn,Turn+Rot.RotateVector({2.,-D*6.,-.8}));
        }else if(Id==3){
            // Bring the four short inner leads to collars on the underside
            // of the service rail. The rail itself starts at z=62.05.
            const double YSocket=Socket(J);
            Cord(At(X,Exit,Z),At(X,Exit+D*Reach,Z+9.),At(1.,YSocket,53.),At(1.,YSocket,58.),.76);
            Beam(At(1.,YSocket,57.95),At(1.,YSocket,61.63),.76,CableGrey,true);
            // Hollow strain relief. Keep the centre open for the jacket.
            for(double S:{-1.,1.}){
                Block(1.+S*.75,YSocket,61.33,.44,1.94,1.51,Seal);
                Block(1.,YSocket+S*.75,61.33,1.06,.44,1.51,Seal);
            }
        }else Cord(At(X,Exit,Z),At(X,Exit+D*Reach,Z),At(X,Exit+D*Reach,61.),At(1.,Socket(J),63.4),.76);
    };
    auto Mark=[&](const char* Word,double X,double Y,double Z,double Size,double Slope,int Tone){
        DeviceLettering(At,Word,X,Y,Z,Size,Slope,Tone);
    };
    auto Pin=[&](double X,double Y,double Z,double Diam){
        Disk(X,Y,Z,.13,Diam,Iron);
        Disk(X-.12,Y,Z,.06,Diam*.56,Alloy);
        Block(X-.196,Y,Z,.04,Diam*.42,Diam*.105,Dark);
    };
    const double Span=Hybrid&&HasPack&&!Sun?41.:Hybrid || HasPack?28.:22.;
    if(!Sample && G){
    if(B.paired() && HasPack && !Hybrid && ShowPack)
        UpgradePeer(*G,Rot,FootZ+Lift,Ready);
    // The floor-standing Solarbank has no bridge over its lid. Its feet
    // carry the plinth. A facade bracket must still reach the wall bolts.
    // Both rails bear on the underside of the tray. Their top faces used
    // to coincide with the exposed shelf and flicker in the placement view.
    const double RailTop=Plinth-(B.paired()?.96:.80);
    const double PostTop=Solix?(Mounted?FootZ+FSolixPort::height(Id)-6.:RailTop):
                         Micro?(Id==6?54.:46.):64.;
    const double PostEnd=PostTop+(Solix && !Mounted?0.:Lift);
    for(double S:{-1.,1.}){
        const double Post=S*(Hybrid&&HasPack?22.:Hybrid&&!Sun?20.5:16.);
        const double Back=Mounted || B.paired()?22.8:18.9;
        Block(Back,Post,(PostEnd+2.)*.5,3.4,3.8,PostEnd-2.,Zinc);
        Block(Back-1.74,Post,(PostEnd+2.)*.5,.12,1.42,PostEnd-6.,Iron);
        // The left upright of a split G3 rack sits behind the inverter.
        // Leave the BAT glands and cable bends clear below it.
        const bool SplitLeg=Hybrid && !Sun && HasPack && S<0.;
        if(!Mounted){
            Block(SplitLeg?9.:0.,Post,.76,SplitLeg?25.:43.,5.8,1.52,Rubber);
            Block(SplitLeg?9.4:.4,Post,2.1,SplitLeg?24.:42.,4.7,1.48,Iron);
            Beam(At(SplitLeg?-2.:Hybrid&&!HasPack?11.:-12.,Post,2.75),At(Back,Post,HasPack?RailTop-.57:Plinth+10.),2.3,Zinc);
        } else {
            for(double Z:{9.,PostTop-5.})Pin(Back-1.83,Post,Z,2.);
            if(HasPack)Beam(At(Back,Post,1.5),At(SplitLeg?-2.:-14.,Post,RailTop-.57),2.1,Iron);
        }
        if(!Micro && !Solix)Block((Back-3.)*.5,Post,63.4+Lift,Back+3.,2.2,1.6,Iron);
        if(HasPack){
            const double Extent=SplitLeg?3.:19.;
            Block((Back-Extent)*.5,Post,RailTop-.78,Back+Extent,3.4,1.56,Iron);
        }
    }
    if(HasPack){
        if(B.paired())UpgradePlinth(At(0.,0.,Plinth),Rot,0);
        else if(Hybrid && !Sun){
            // Only the separate battery sits on the floor plate. Keep the
            // inverter's underside clear for the boots and strain reliefs.
            Block(-.5,28.2,Plinth-.42,38.,32.,.84,Zinc);
            Block(-19.42,28.2,Plinth-.61,.5,31.84,1.4,Iron);
        }else{
            Block(-.5,0.,Plinth-.42,38.,Span*2.,.84,Zinc);
            Block(-19.42,0.,Plinth-.61,.5,Span*2.-.16,1.4,Iron);
        }
    }
    if(Lift>0.){
        for(int I=0;I<B.packs;++I)
            UpgradeModule(At(B.pack==solar::venusDPack?-4.:UpgradePackX(Id,B.pack),0.,
                (B.pack==solar::venusDPack?Plinth:FootZ)+I*UpgradePitch(B.pack)),Rot,B.pack,Ready);
        Shift=Lift;
    }
    if(Hybrid || Micro){
        const double CrossZ=Hybrid?37.:Id==6?52.:44.;
        Block(16.2,0.,CrossZ,2.,Span*2.,5.,Iron);
        for(double S:{-1.,1.})Block(19.,S*(Hybrid&&HasPack?22.:Hybrid&&!Sun?20.5:16.),CrossZ,5.6,3.,3.8,Zinc);
    }
    if(!Ready && !ShowPack)return;
    }
    if(Ready && !Micro && !Solix && ((!Sample && G) || RemoteRack)){
        DrawingRail=true;
        if(RemoteRack){
            for(double S:{-1.,1.}){
                Block(22.5,16.*S,50.,3.8,4.,27.,Zinc);
                Block(9.75,16.*S,63.4,25.5,2.2,1.6,Iron);
            }
        }
        const double RailWidth=Hybrid&&HasPack?47.:Hybrid&&!Sun?44.:36.;
        Cap(-.9,0.,63.6,6.7,RailWidth,3.1,.65,Carbon);
        if(B.paired()){
            // The four original sockets stay exposed on the front edge.
            // A covered rear trough carries their jacket bends to the posts.
            Block(20.8,0.,33.7-Lift*.5,1.21,32.,61.+Lift,Iron);
            Block(13.45,0.,68.4,15.2,35.8,11.8,Dark);
            Block(13.43,0.,74.42,15.55,36.3,.58,Zinc);
            Block(13.42,0.,74.77,14.2,33.8,.24,Iron);
            // Grip each rear-fed lead along the riser. No post is added
            // where the chosen approach is from a side or through a wall.
            if(!Mounted && !solar::Build::indoor(Face)){
                for(int I=0;I<B.count;++I)if(!B.lines[I].feed && (!B.multiPV() || B.stationFor(I)==RailStation)
                        && (!B.groupedPV() || B.lines[I].port<4)){
                    const double Y=Socket(B.multiPV()?B.inputFor(I):B.lines[I].port);
                    Block(26.06,Y,37.-Lift*.5,2.4,3.8,70.+Lift,Iron);
                    for(double R:{.09,.5,.92}){
                        const double H=(70.+Lift)*R+2.-Lift;
                        Block(25.44,Y,H,6.65,2.2,1.71,Zinc);
                        Block(28.53,Y,H,1.36,2.74,2.1,Dark);
                    }
                    Block(23.95,Y,71.8,6.61,4.14,1.02,Iron);
                }
            }
            for(double S:{-1.,1.}){
                Block(3.65,17.41*S,67.17,13.2,1.21,7.44,Dark);
                Block(20.22,17.5*S,68.6,3.81,1.2,10.5,Zinc);
                for(int N=0;N<5;++N)Block(9.4+N*1.73,18.*S,69.2,.72,.24,5.6,Rim);
            }
        }
        for(int J=0;J<Channels;J++){
            const double Y=Socket(J);
            Beam(At(-3.,Y,64.9),At(-3.,Y,66.1),3.7,Iron,true);
            if(B.branchCount(J)>1){
                Block(-3.,Y,66.28,3.54,5.67,1.25,Seal);
                for(int Pole:{-1,1}){
                    const auto Seat=At(-3.,Y+Pole*1.55,68.);
                    const auto Up=Rot.RotateVector(FVector::UpVector);
                    Beam(Seat-Up*1.37,Seat,1.91,Graphite,true);
                    Beam(Seat-Up*.69,Seat-Up*.23,2.04,Pole>0?0xa03223:Iron,true);
                }
            }else{
                Beam(At(-3.,Y,66.),At(-3.,Y,68.),3.04,Seal,true);
                Beam(At(-3.,Y,67.18),At(-3.,Y,67.67),3.25,Zinc,true);
                Beam(At(-3.,Y,68.),At(-3.,Y,68.05),1.68,Carbon,true);
            }
            constexpr const char* Numbers[]={"1","2","3","4"};
            Mark(Numbers[J],-4.32,Y,63.55,.91,0.,White);
        }
        DrawingRail=false;
    }
    if(const auto* TrialModel=B.labModel();TrialModel && !Sample && !TrialSource)
    {
        // The stand and cable routes stay with the home. Only the test
        // enclosure changes, using the physical dimensions of the variant.
        const double TW=TrialModel->width, TH=TrialModel->height, TD=TrialModel->depth;
        const auto IsTrial=[&](const char* Key){ return FCStringAnsi::Strcmp(TrialModel->key,Key)==0; };
        auto SideTrialPorts=[&](bool Jackery){
            // Front view: DC in a vertical row on the left rear edge.
            const double Half=TW*.5,Back=TD*.5;
            for(int J=0;J<TrialModel->inputs;++J){
                const double Z=Jackery?Plinth+TH-7.4-J*8.8:Plinth+27.8-J*6.1;
                for(double Pole:{-1.,1.}){
                    const double X=Back-(Jackery?5.4:2.5);
                    const double H=Z+(Jackery?2.2:1.3)*Pole;
                    const double Tip=-Half+(Jackery?.8:-.2);
                    Beam(At(X,-Half+(Jackery?2.04:1.2),H),At(X,Tip+.29,H),1.85,Seal,true);
                    Beam(At(X,Tip+.29,H),At(X,Tip,H),1.52,(Pole>0.)!=(Jackery && J==1)?0xab4231:Steel,true);
                    if(J>=B.count) continue;
                    const double Lane=-Half-4.-J*1.35+Pole*.36;
                    const auto Corner=At(Back+2.,Lane,Z+Pole*.49);
                    Cord(At(X,Tip,H),At(X,Lane,H),At(Back,Lane,Z+Pole*.49),Corner,.54);
                    Cord(Corner,At(Back+4.,Lane,Z+9.),At(14.,Socket(J)+Pole,57.),
                         At(2.,Socket(J)+Pole*.46,63.4),.54);
                }
            }
            for(int J=0;J<2;++J){
                const double H=Jackery?Plinth+TH-6.4-J*11.5:Plinth+26.8-J*8.4;
                const double X=Back-(Jackery?(J?4.2:2.7):2.5),Y=Half-(Jackery?1.9:1.2);
                Beam(At(X,Y-.38,H),At(X,Y+1.43,H),J?4.6:3.4,Seal,true);
                if(J)Block(X,Y+1.52,H,5.2,.43,5.21,SlateGrey);
                else for(double K:{-1.,0.,1.})
                    Beam(At(X+K*.6,Y+1.43,H+(K?-.3:.5)),At(X+K*.6,Y+1.75,H+(K?-.3:.5)),.33,Silver,true);
            }
        };
        auto PressedSheet=[&](double X,double Y,double Z,double Width,double Height,double Slope,int Tone){
            Part(At(X,Y,Z),{.23,Width,Height*std::hypot(1.,Slope)},Tone,
                Rot*FQuat(FVector::RightVector,FMath::Atan(Slope)));
        };
        // The second MS-A2 is a complete cabinet on its own feet. Share a
        // wide bench while keeping the microinverter and grid lead in place.
        if(DualMS && G){
            for(double K:{-1.,1.}){
                Block(-1.5,K*42.,Plinth-.42,36.,28.,.84,Zinc);
                Block(0.,K*47.,(Plinth-.84+1.02)*.5,26.,2.8,Plinth-.84-1.02,Iron);
                Block(0.,K*47.,.51,30.,4.,1.02,Rubber);
            }
        }
        if(TrialCabinet && Ready)TrialACLead(B,*TrialModel,Plinth,Offset-(DualMS?29.:0.));
        for(int Cabinet=0;Cabinet<(DualMS?2:1);++Cabinet)
        {
            CabinetY=DualMS?(Cabinet?29.:-29.):0.;
            #include "SolarLabCabinets.inl"
        }
        if(IsTrial("indevolt3000pro"))
        {
            // SolidFlex main unit: four staggered DC pairs on the left,
            // separate grid and backup outlets on the right, passive rear fins.
            const double FX=-TD*.5,Rear=TD*.5,Half=TW*.5,TopZ=Plinth+TH;
            const double CenterZ=Plinth+TH*.5+.2;
            Case(-1.,0.,CenterZ,TD-2.,TW-2.8,TH-.4,.56,0x646e88);
            Cap(FX+.26,0.,CenterZ,.71,TW,TH-.46,.36,0x8992aa);
            Cap(FX-.12,1.08-Half+3.1,CenterZ,.16,6.2,TH-.69,.18,0x050812);
            Block(FX-.22,6.34-Half,CenterZ,.12,.28,TH-6.2,0x016dbe);
            Block(FX-.31,6.34-Half,CenterZ,.09,.13,TH-6.8,Ice);
            Mark("INDEVOLT",FX-.18,Half-7.5,TopZ-3.1,1.38,0.,0xf7fbff);
            for(double D:{-1.,1.})
            {
                for(double Dx:{-1.,1.}) Block(Dx*6.4,D*(Half-3.),Plinth+.24,2.1,2.1,.48,Rubber);
                Block(-.8,D*(Half-.88),TopZ-.94,17.4,1.65,1.67,0x818ba4);
                Block(-.7,D*(Half-.8),TopZ-6.2,17.1,1.54,1.06,0x7d88a0);
                Block(-.77,D*(Half-.78),Plinth+1.25,17.2,1.5,1.6,0x747e99);
            }
            for(int K=-12;K<=12;++K)
                Block(Rear-1.,K*1.35,Plinth+12.9,1.99,.26,22.,0x42495f);
            // SolidFlex §4.1. On the left wall the projecting radio is
            // forward of PV1–4. The LAN/RS485 caps are below Wi-Fi.
            Block(-3.7,-Half+.06,Plinth+9.3,7.8,1.72,14.5,0x545e76);
            Block(-3.7,-Half-.8,Plinth+8.9,5.4,.15,7.2,0x747e97);
            for(double D:{-1.,1.}){
                Beam(At(-3.7+D*2.1,-Half-.78,Plinth+2.9),At(-3.7+D*2.1,-Half-1.14,Plinth+2.9),1.4,Graphite,true);
                Block(-3.7+D*2.1,-Half-1.14,Plinth+2.9,.9,.13,.6,Seal);
                for(double Zp:{3.,9.3,15.6})
                    Beam(At(-3.7+D*3.2,-Half-.78,Plinth+Zp),At(-3.7+D*3.2,-Half-.96,Plinth+Zp),.6,Steel,true);
            }
            for(int N=0;N<3;++N)for(int T=-3;T<=3;++T)
                Block(-3.7+T*.55,-Half-.89,Plinth+9.2+N*.8-.087*T*T,.58,.11,.21,Graphite);
            Block(-3.7,-Half+.7,Plinth+17.4,7.1,2.18,2.4,0x747e97);
            Beam(At(-3.7,-Half-.39,Plinth+17.7),At(-3.7,-Half-.7,Plinth+17.7),1.25,0x79f0c3,true);
            Block(3.38,-Half+.98,Plinth+8.8,7.42,.96,14.8,0x545e76);
            Block(3.4,Half-1.22,Plinth+9.65,7.2,.54,15.42,0x474e63);
            for(int J=0;J<2;++J)
            {
                const double Zc=Plinth+7.86+J*6.57;
                Beam(At(3.4,Half-1.12,Zc),At(3.4,Half+.14,Zc),J?3.4:5.,Seal,true);
                Beam(At(3.4,Half+.1,Zc),At(3.4,Half+.2,Zc),J?2.45:4.1,Carbon,true);
                for(double D:{-1.,1.})
                    Beam(At(3.4+D*.74,Half+.18,Zc),At(3.4+D*.74,Half+.3,Zc),.46,0x06080c,true);
            }
            for(int J=0;J<TrialModel->inputs;++J)
            {
                const double Zc=Plinth+15.-J*3.5;
                const auto Guide=At(4.,-Half-3.6,Zc+.78);
                for(int K=0;K<2;++K)
                {
                    const double Xc=5.2-K*2.4,Zp=Zc+K*1.6;
                    const auto Port=At(Xc,-Half-.7,Zp);
                    Beam(At(Xc,-Half+1.,Zp),Port,1.64,Carbon,true);
                    Beam(Port,At(Xc,-Half-.83,Zp),.93,0x080a0f,true);
                    if(J<B.count) Beam(Port,Guide,.58,Seal,true);
                }
                if(J<B.count) Cord(Guide,At(18.,-Half-6.,Zc+2.),At(20.,Socket(J),60.),At(2.,Socket(J),63.4),.84);
            }
        }
        else if(IsTrial("conowcbe2000pro") || IsTrial("conowlyra2500pro"))
        {
            const bool Tower=IsTrial("conowlyra2500pro");
            const double FX=-TD*.5,Rear=TD*.5,Half=TW*.5,TopZ=Plinth+TH;
            for(double Dx:{-1.,1.}) for(double Dy:{-1.,1.})
                Block(Dx*(Rear-4.),Dy*(Half-4.),Plinth+.35,3.7,3.7,.7,Rubber);
            if(Tower)
            {
                // Lyra: two rear-side harnesses and a full-height passive
                // heat sink. The face is recessed into the dark outer frame.
                Case(-2.8,0.,Plinth+TH*.5+.35,TD-5.6,TW,TH-.7,1.3,0x44484e);
                Cap(FX-.05,0.,Plinth+TH*.5+1.1,.33,TW-1.1,TH-3.8,.87,0xeff1f2);
                for(int K=-16;K<=16;++K)
                    Block(FX-.226,K*.71,Plinth+26.,.047,.088,34.,0xd0d5da);
                Block(FX-.09,0.,Plinth+2.42,.34,TW-3.,.43,0x2cabff);
                Block(FX-.29,0.,Plinth+2.49,.084,TW-3.1,.16,Ice);
                Mark("CONOW",FX-.33,0.,Plinth+5.9,1.18,0.,Carbon);
                Mark("LYRA 2500",FX-.31,0.,Plinth+4.24,.62,0.,Steel);
                Case(Rear-3.55,0.,Plinth+21.3,4.2,TW-2.,39.2,.72,Carbon);
                for(int K=-14;K<=14;++K)
                    Block(Rear-1.12,K*.72,Plinth+17.6,2.2,.29,31.2,0x11151c);
                for(double D:{-1.,1.})
                {
                    Block(-2.8,D*Half,TopZ-4.9,15.2,.32,3.5,Seal);
                    Block(-2.8,D*(Half+.17),TopZ-6.64,15.,.11,.26,Steel);
                    const double Y=D*3.1;
                    Beam(At(Rear-2.,Y,TopZ-6.5),At(Rear-.21,Y,TopZ-5.55),5.5,Seal,true);
                    for(double Pn:{-1.,1.})
                        Beam(At(Rear-.22,Y+Pn*.86,TopZ-5.55),At(Rear-.02,Y+Pn*.86,TopZ-5.45),.61,0x080a0b,true);
                }
                // Two branch leads provide four string inputs, as shown
                // in the Lyra kit. The two rear AC outlets remain separate.
                for(int J=0;J<2;++J){
                    const double HubZ=Plinth+21.1-J*7.;
                    Block(8.6,Half-.8,HubZ,3.5,.8,4.,Graphite);
                    Beam(At(8.6,Half-1.,HubZ),At(8.6,Half+.6,HubZ),3.2,Seal,true);
                    Beam(At(8.6,Half+.6,HubZ),At(8.6,Half+1.1,HubZ),2.6,Iron,true);
                }
                Beam(At(8.6,Half-1.,Plinth+28.4),At(8.6,Half+.7,Plinth+28.4),3.5,Seal,true);
                Beam(At(8.6,Half-1.,Plinth+32.3),At(8.6,Half+.24,Plinth+32.3),1.8,Silver,true);
                Beam(At(8.6,Half-1.,Plinth+5.9),At(8.6,Half+.24,Plinth+5.9),2.8,Graphite,true);
            }
            else
            {
                // One CBE main unit, without the optional stack modules.
                Case(-2.2,0.,Plinth+TH*.5+.35,TD-4.4,TW,TH-.7,1.13,0x6a6d75);
                Case(Rear-2.5,0.,Plinth+18.6,4.1,TW-2.5,32.2,.9,Carbon);
                for(int J=0;J<40;++J)Block(Rear-.61,(J-19.5)*1.22,Plinth+18.55,1.25,.4,30.3,Graphite);
                Cap(FX-.1,0.,TopZ-5.2,.43,TW-.38,9.86,.57,0x090b0f);
                Block(FX-.18,0.,TopZ-10.43,.35,TW-.65,.53,0xdfebf5);
                Mark("SOC",FX-.39,0.,TopZ-5.2,1.63,0.,0xe9f1fb);
                for(int J=0;J<4;++J) Block(FX-.37,-8.,TopZ-6.2+J*.64,.22,1.36,.34,Ice);
                Mark("CONOW",FX-.16,0.,Plinth+5.4,1.65,0.,Seal);
                for(double D:{-1.,1.})
                {
                    Block(-.3,D*Half,TopZ-5.4,21.,.19,7.8,Seal);
                    Block(-.3,D*(Half+.11),TopZ-5.4,17.4,.12,5.9,SlateGrey);
                    Block(-.3,D*(Half+.21),TopZ-5.1,16.3,.12,4.5,Carbon);
                    for(int J=-9;J<=9;++J)
                        Block(J*1.14,D*(Half+.09),Plinth+12.8,.43,.32,20.5,SlateGrey);
                }
            }
            if(!Tower){
                SideTrialPorts(false);
                for(double Zp:{15.7,19.6}){
                    Beam(At(Rear-7.3,Half-.2,Plinth+Zp),At(Rear-7.3,Half+.91,Plinth+Zp),2.8,Graphite,true);
                    Block(Rear-7.3,Half+.96,Plinth+Zp,1.4,.13,1.,Seal);
                }
                Beam(At(Rear-7.3,Half-.2,Plinth+24.7),At(Rear-7.3,Half+.91,Plinth+24.7),1.8,Steel,true);
                Beam(At(Rear-4.6,Half-.2,Plinth+10.3),At(Rear-4.6,Half+.91,Plinth+10.3),2.2,Graphite,true);
                return;
            }
            for(int J=0;J<TrialModel->inputs;++J)
            {
                const double HubZ=Plinth+21.1-(J/2)*7.,TipZ=HubZ+(J%2?-1.6:1.6);
                const auto Guide=At(17.,15.7,TipZ);
                for(double D:{-1.,1.}){
                    const double TipY=15.7+D*1.1;
                    Cord(At(8.6-D*.7,Half+.8,HubZ),At(8.6-D*.7,15.7,TipZ),At(9.8,TipY,TipZ),At(12.6,TipY,TipZ),.52,5);
                    Beam(At(12.6,TipY,TipZ),At(14.2,TipY,TipZ),1.6,Seal,true);
                    Beam(At(13.8,TipY,TipZ),At(14.1,TipY,TipZ),1.8,D>0.?0x94352a:Iron,true);
                    Beam(At(14.2,TipY,TipZ),At(15.3,TipY,TipZ),1.2,Carbon,true);
                    if(J<B.count)Beam(At(15.3,TipY,TipZ),Guide,.46,Carbon,true);
                }
                if(J<B.count) Cord(Guide,Guide+Rot.RotateVector({4.,0.,0.}),At(19.,Socket(J),60.),At(2.,Socket(J),63.4),.84);
            }
        }
        else if(IsTrial("hp2000ultra"))
        {
            // HomePower 2000 Ultra, EU manual §§3.2–3.3. Continuous
            // light at the top bevel, with the key at its right end.
            constexpr int Trim=0xe67434;
            const double BodyZ=Plinth+TH*.5+.5,FrontX=-TD*.5,Rear=TD*.5,TopZ=Plinth+TH;
            Case(-4.3,0.,BodyZ,TD-8.6,TW,TH-1.,1.5,0xe1e4e6);
            Case(Rear-3.9,0.,BodyZ,9.6,TW-3.8,TH-1.3,.8,0xcacdd0);
            Cap(FrontX+.75,0.,BodyZ,1.8,TW-5.7,TH-1.18,.7,0xf0f1f0);
            Cap(FrontX-.19,-.4,TopZ-1.3,.12,30.6,.7,.33,Steel);
            Block(FrontX-.28,-.4,TopZ-1.3,.11,30.3,.4,Trim);
            Disk(FrontX-.19,16.9,TopZ-1.3,.12,1.6,Steel);
            Disk(FrontX-.29,16.9,TopZ-1.3,.12,1.2,Silver);
            Mark("JACKERY",FrontX-.28,0.,Plinth+17.,2.34,0.,Trim);
            Mark("HOMEPOWER 2000 ULTRA",FrontX-.28,0.,Plinth+7.34,.66,0.,Steel);
            for(int J=0;J<34;++J)Block(Rear-.2,(J-16.5)*1.1,BodyZ,.4,.4,TH-2.1,Silver);
            for(double Sign:{-1.,1.})
            {
                Block(-3.7,Sign*TW*.5,TopZ-7.5,13.6,.19,7.5,Silver);
                Block(-3.7,Sign*(TW*.5+.11),TopZ-7.7,11.4,.19,4.8,SlateGrey);
                Block(-3.7,Sign*(TW*.5+.12),TopZ-6.4,11.2,.57,2.,Trim);
                for(double D:{-1.,1.})
                    Beam(At(-3.7+4.6*D,Sign*(TW*.5+.39),TopZ-6.4),At(-3.7+4.6*D,Sign*(TW*.5+.53),TopZ-6.4),1.,Steel,true);
                Block(Rear-3.9,Sign*(TW*.5-1.),Plinth+3.2,7.,2.,4.1,Pearl);
                for(double Xs:{-1.,1.}) Block(Xs*(TD*.5-3.),Sign*(TW*.5-3.),Plinth+.34,4.,4.,.68,Rubber);
            }
            Beam(At(Rear-6.4,TW*.5-2.,TopZ-6.4),At(Rear-6.4,TW*.5-.8,TopZ-6.4),2.2,Seal,true);
            Beam(At(Rear-2.7,TW*.5-2.,TopZ-10.5),At(Rear-2.7,TW*.5-.9,TopZ-10.5),2.2,Graphite,true);
            SideTrialPorts(true);
        }
        else
        {
            // Microinverter styling is keyed by model, independent of the
            // positions and number of battery rows in the trial catalogue.
            const bool Deye=IsTrial("sunm80g4") || IsTrial("sunm60g4") || IsTrial("sunm100g4");
            const bool Neo=IsTrial("neo800mx"), EZ=IsTrial("ez1m"), Stream800=IsTrial("streammicro");
            if(!Deye && !Neo && !EZ && !Stream800 && !IsTrial("evt800b"))return;
            #include "SolarTrialMicro.inl"
            if(EZ || Deye || Neo){
                // Q0, NEO and EZ1 have downward DC pairs. The Q0 AC
                // tail descends from the relay, not from the silver case.
                const double Centre=Deye?3.425:0.,Base=44.-(Neo?20.9:EZ?17.7:TH)*.5;
                for(double S:{-1.,1.})for(double K:{-1.,1.}){
                    const double Y=Centre+S*(Deye?7.2:Neo?7.9:4.4)+K*(Deye?1.05:Neo?1.6:1.3);
                    Beam(At(13.,Y,Base+.12),At(13.,Y,Base-1.36),1.78,Seal,true);
                    Beam(At(13.,Y,Base-1.34),At(13.,Y,Base-3.37),1.32,Carbon,true);
                    Beam(At(13.,Y,Base-3.37),At(13.,Y,Base-3.52),.82,K>0.?Steel:Iron,true);
                }
                Beam(At(13.,Centre,Base+.12),At(13.,Centre,Base-3.88),1.28,Seal,true);
                if(Deye){
                    Beam(At(13.,-10.6,42.),At(13.,-10.6,31.),1.02,Carbon,true);
                    Beam(At(13.,-10.6,31.2),At(13.,-10.6,27.1),2.57,Seal,true);
                    Beam(At(13.,-10.6,27.8),At(13.,-10.6,26.83),2.83,Carbon,true);
                }else{
                    const double Y=-TW*.5,Z=Neo?48.55:48.74;
                    Beam(At(13.,Y+.15,Z),At(13.,Y-4.01,Z),1.03,Carbon,true);
                    Beam(At(13.,Y-3.91,Z),At(13.,Y-7.15,Z),2.14,Seal,true);
                    Beam(At(13.,Y-6.64,Z),At(13.,Y-7.31,Z),2.46,Carbon,true);
                }
                return;
            }
            for(double Sign:{-1.,1.})
            {
                const double Side=Sign*TW*.5;
                for(double K:{-1.,1.})
                {
                    const double Z=44.9+K*1.14;
                    Beam(At(13.,Side,44.9+K*.46),At(13.,Side+Sign*4.86,Z),.64,Seal,true);
                    Beam(At(13.,Side+Sign*4.75,Z),At(13.,Side+Sign*7.39,Z),1.38,Carbon,true);
                    Beam(At(13.,Side+Sign*7.3,Z),At(13.,Side+Sign*7.82,Z),1.07,Seal,true);
                }
            }
        }
        return;
    }
    // Grilled fan on a horizontal service plate. X runs towards the wall.
    auto BottomFan=[&](double X,double Y,double Z,double Size){
        Block(X,Y,Z-.09,Size,Size,.18,Carbon);
        Beam(At(X,Y,Z-.18),At(X,Y,Z-.28),Size*.91,Seal,true);
        Beam(At(X,Y,Z-.28),At(X,Y,Z-.39),Size*.23,Rim,true);
        for(int J=0;J<8;++J){
            const double A=J*UE_PI*.25;
            Beam(At(X+Size*.11*std::cos(A),Y+Size*.11*std::sin(A),Z-.32),
                 At(X+Size*.46*std::cos(A+.32),Y+Size*.46*std::sin(A+.32),Z-.32),Size*.05,Steel,true);
        }
    };
    if(Sun){
        // MB0 and MAP0 share a separate S1 tower. Every E1 contributes
        // 360 mm below the single 150 mm C1, including the carton view.
        const int Modules=Map0?Id-solar::mapSeries::first:Id==21?2:0;
        // A single datum for each socket and its mating connector.
        auto SunPort=[&](int J,double Pole){
            return Map0?FVector(-2.83-1.91*Pole,-15.71+3.1*J,6.5):
                        FVector(-3.74-1.92*Pole,-13.6+3.45*J,6.7);
        };
        const double LidZ=10.5+36.*Modules;
        const double Bank=InCarton?67.:B.stationOffset(1);
        const double S=Bank>0.?1.:-1.;
        constexpr int Shell=0xe7e6e2, Trim=0xacada8, Ink=0x32353a;
        if(ShowPack && Modules>0){
            if(!InCarton){
                for(double J:{-24.,24.}){
                    Block(-1.5,Bank+J,1.42,27.,4.,2.84,Rubber);
                    if(Mounted){
                        // Wall posts behind the tower. The foot rests on a
                        // bracket arm below the rubber pad; the two ties stop
                        // at the rear panel (X = 11.25) instead of running
                        // through the E1 modules and the C1.
                        Block(22.,Bank+J,(LidZ+1.72)*.5,4.,4.,LidZ+6.28,Iron);
                        Block(3.5,Bank+J,-1.2,37.,2.6,2.4,Zinc);
                        for(double Z:{LidZ*.5,LidZ-4.5})Block(15.625,Bank+J,Z,8.75,2.6,2.4,Zinc);
                    }
                }
                Block(-1.5,Bank,2.81,26.,58.,.38,Steel);
            }
            for(int J=0;J<Modules;++J){
                const double Z=21.+J*36.;
                Case(-1.5,Bank,Z,25.5,59.,35.76,1.37,Shell);
                Cap(-14.18,Bank,Z,.38,57.85,34.21,1.24,0xf2f1ee);
                Block(-1.5,Bank,Z+17.9,24.3,57.3,.24,Iron);
                for(double Edge:{-1.,1.}){
                    // Vertical flutes span the E1 side trim under each C1.
                    Block(-1.5,Bank+Edge*29.48,Z,22.2,.12,33.2,Trim);
                    for(int N=-10;N<=10;++N)
                        Block(-1.5+N,Bank+Edge*29.58,Z,.4,.10,32.8,Zinc);
                    Beam(At(-9.9,Bank+Edge*29.51,Z+13.64),
                        At(-9.9,Bank+Edge*29.67,Z+13.64),.6,Ink,true);
                }
            }
            Case(-1.5,Bank,LidZ,25.5,59.,14.98,1.47,Shell);
            for(double Edge:{-1.,1.}){
                for(int N=-10;N<=10;++N)
                    Block(-1.5+N,Bank+Edge*29.55,LidZ-.5,.4,.12,11.,Zinc);
                if(Edge>0.) Beam(At(2.7,Bank+29.43,LidZ+2.8),At(2.7,Bank+29.78,LidZ+2.8),2.4,Ink,true);
                else {
                    // Left-hand C1 service panel. The second pair remains capped.
                    Block(1.05,Bank-29.65,LidZ+.35,8.35,.4,7.58,Trim);
                    for(double Pole:{-1.,1.}){
                        const double Tip=LidZ+.35+Pole*1.96;
                        Beam(At(3.,Bank-29.8,Tip),At(3.,Bank-31.35,Tip),2.08,Ink,true);
                        Beam(At(3.,Bank-31.35,Tip),At(3.,Bank-32.05,Tip),1.77,Seal,true);
                        Beam(At(-1.,Bank-29.8,Tip),At(-1.,Bank-30.52,Tip),2.08,Ink,true);
                    }
                }
                Beam(At(-14.58,Bank+Edge*4.6,LidZ-1.1),
                    At(-14.72,Bank+Edge*4.6,LidZ-1.1),.8,Trim,true);
            }
            Cap(-14.23,Bank,LidZ-1.1,.48,13.9,4.6,2.28,Trim);
            Cap(-14.51,Bank,LidZ-1.1,.23,13.6,4.3,2.13,Pearl);
            Mark("HUAWEI",-14.72,Bank,LidZ-1.,.88,0.,Steel);
            Block(-14.73,Bank,LidZ-2.9,.2,3.2,.3,Ready?Light:Steel);
            if(Ready && !InCarton){
                // LUNA2000-S1 figs. 2-6, 5-1 and 5-4. BAT+/BAT- are
                // on the left of the C1 even when it stands on the left
                // of the inverter. A single tower uses BAT1 on the MB0.
                const double StartY=SunPort(Map0?2:4,1.).Y;
                const double EndY=Bank-28.,Entry=StartY+S*3.;
                const double Length=std::abs(EndY-Entry),MidY=(EndY+Entry)*.5;
                Block(14.55,MidY,4.59,3.54,Length,3.31,Iron);
                Block(14.55,MidY,6.32,3.74,Length,.18,Trim);
                Block(14.55,EndY,LidZ*.5,3.54,3.3,LidZ-8.8,Iron);
                for(double Pole:{-1.,1.}){
                    const auto Port=SunPort(Map0?2:4,Pole);
                    const int Color=Pole>0.?0xab3224:0x151619;
                    const double X=Port.X,Y=Port.Y,Z=Port.Z;
                    const double Low=Pole>0.?3.45:4.48,Guide=14.55+Pole*.68;
                    const double Lane=Y-S*Pole*.71;
                    Beam(At(X,Y,Z),At(X,Y,Z-.89),1.37,Seal,true);
                    Beam(At(X,Y,Z-.89),At(X,Y,Z-1.23),1.25,Color,true);
                    Cord(At(X,Y,Z-1.23),At(X,Y,Low),At(X+1.6,Lane,Low),At(8.7,Lane,Low),.61,12,Color);
                    Cord(At(8.7,Lane,Low),At(13.2,Lane,Low),At(Guide,Entry-S*1.52,4.59),
                        At(Guide,Entry,4.59),.61,10,Color);
                    Beam(At(Guide,Entry,4.59),At(Guide,EndY,4.59),.61,Color,true);
                    Beam(At(Guide,EndY,4.59),At(Guide,EndY,LidZ-5.),.61,Color,true);
                    const double Tip=LidZ+.35+Pole*1.96;
                    Cord(At(Guide,EndY,LidZ-5.),At(Guide,EndY,Tip),At(Guide,Bank-35.8,Tip),
                        At(9.7,Bank-35.8,Tip),.61,12,Color);
                    Cord(At(9.7,Bank-35.8,Tip),At(5.2,Bank-35.8,Tip),At(3.,Bank-35.8,Tip),
                        At(3.,Bank-33.44,Tip),.61,9,Color);
                    Beam(At(3.,Bank-33.44,Tip),At(3.,Bank-33.05,Tip),1.31,Color,true);
                    Beam(At(3.,Bank-33.05,Tip),At(3.,Bank-32.05,Tip),1.62,Seal,true);
                }
            }
        }
        if(!Ready)return;
        // Both European SUN2000 fronts use a small central dark window.
        // The narrow status strip sits below the silver emblem, not in
        // three large portholes across the cover. Keep power on the badge.
        auto SunWindow=[&](double X,double W,double H){
            Cap(X+.056,0.,33.,.19,W+.36,H+.36,H*.49,0xabadb1);
            Cap(X,0.,33.,.21,W,H,H*.49,0x242529);
            for(int Ray=-3;Ray<=3;++Ray){
                const double U=Ray/3.;
                Beam(At(X-.13,U*.42,32.91),At(X-.13,U*1.28,34.87-U*U*1.16),.29,Pearl,true);
            }
            Mark("HUAWEI",X-.18,0.,32.22,.62,0.,Pearl);
            for(int J=-1;J<=1;++J)Block(X-.13,1.1*J,33.-H*.5+.48,.12,.8,.27,Light);
        };
        // SUN2000 MAP0 fig. 2-8 / MB0 fig. 2-11. The left DC isolator
        // and right grounding screws are recessed behind the white fascia.
        auto SunIsolator=[&](double X,double Edge,double Z){
            Beam(At(X,-Edge+1.91,Z),At(X,-Edge+.26,Z),4.,Ink,true);
            Beam(At(X,-Edge+.26,Z),At(X,-Edge+.13,Z),3.,Carbon,true);
            Block(X,-Edge+.15,Z,1.,.31,3.4,Seal);
            Block(X,-Edge,Z+.9,.21,.08,.8,Silver);
            for(double K:{-1.,1.})
                Beam(At(X,Edge-1.94,Z+K),At(X,Edge-.25,Z+K),.86,Alloy,true);
        };
        if(Map0){
            // SUN2000-5/6/8/10/12K-MAP0. Bracket to face 130 mm.
            // The two DC pairs leave underneath and rise behind the case.
            Case(-.54,0.,33.,8.81,46.,44.8,2.9,0x93989b);
            Cap(-5.41,0.,33.,5.18,49.,46.,3.31,0xe9ebed);
            Cap(-8.04,0.,33.,.16,47.1,44.1,3.42,0xf2f2f2);
            SunWindow(-8.16,14.5,5.7);
            SunIsolator(.38,24.45,18.4);
            for(int N=-15;N<=15;N++)Block(3.83,1.28*N,32.65,2.31,.32,38.5,Steel);
            // A central mounting plate with upper and lower hooks.
            Block(4.47,0.,33.,1.05,9.85,27.12,Alloy);
            for(double K:{-1.,1.}){
                Block(4.57,0.,33.+K*13.4,.91,12.6,1.97,Steel);
                for(double P0:{-3.9,3.9})Beam(At(4.82,P0,33.+K*13.4),At(5.1,P0,33.+K*13.4),.84,Carbon,true);
                if(!InCarton)Block(10.27,14.3*K,36.,10.65,3.7,4.2,Zinc);
            }
            const int KW=B.map0KW();
            const char* Rating=KW==5?"5K":KW==6?"6K":KW==8?"8K":KW==10?"10K":KW==12?"12K":"";
            Mark(Rating,-8.22,17.1,14.1,.84,0.,Steel);
            // MAP0 manual, fig. 2-8. Viewed from beneath, the valve comes
            // first, then three columns with positive and negative rows.
            Block(-2.2,0.,10.51,8.9,41.8,1.43,0xc0c1bf);
            Beam(At(-.58,-19.67,9.83),At(-.58,-19.67,8.94),2.07,Ink,true);
            Beam(At(-.58,-19.67,8.94),At(-.58,-19.67,8.76),1.53,Alloy,true);
            for(int J=-1;J<=1;++J)Block(-.58,-19.67+J*.41,8.74,.94,.13,.06,Seal);
            for(int J=0;J<3;++J)for(double Pole:{-1.,1.}){
                const auto PinAt=SunPort(J,Pole);
                const double X=PinAt.X,Y=PinAt.Y;
                Beam(At(X,Y,9.88),At(X,Y,8.4),2.13,J==2?Steel:Ink,true);
                Beam(At(X,Y,8.4),At(X,Y,6.85),1.61,Seal,true);
                Beam(At(X,Y,6.85),At(X,Y,PinAt.Z),1.43,Pole>0.?0x923625:Steel,true);
                Beam(At(X,Y,6.51),At(X,Y,6.46),Pole>0.?.87:1.04,Seal,true);
                if(J==2 || J>=Channels || InCarton)continue;
                // Front row passes under the rear row before entering its
                // own lane. The two measured player sockets stay unchanged.
                const double Lane=Y+Pole*.63,Low=Pole>0.?3.7:5.1;
                const auto Turn=At(7.8,Lane,Low),Bend=At(9.5,Lane,12.);
                Cord(At(X,Y,6.5),At(X,Y,Low),At(X+2.,Lane,Low),Turn,.54);
                Cord(Turn,At(9.5,Lane,Low),At(9.5,Lane,9.),Bend,.54);
                // Bring both pairs towards the centre before they pass
                // the left mounting arm. Preserve plug spacing and polarity.
                Cord(Bend,At(9.5,Lane+6.,39.),At(9.5,Socket(J)+Pole,60.),At(1.,Socket(J)+Pole*.45,62.6),.54);
            }
            // Smart Dongle (4G/FE), COM and AC have different footprints.
            Block(-4.68,-5.27,9.51,1.96,2.93,.64,Seal);
            Block(-4.68,-5.27,9.13,.91,1.85,.19,Zinc);
            Beam(At(-.95,-2.61,9.87),At(-.95,-2.61,8.02),2.99,Ink,true);
            Beam(At(-.95,-2.61,8.02),At(-.95,-2.61,7.77),2.4,Seal,true);
            for(double Y:{4.47,16.18}){
                Block(-2.75,Y,9.05,6.1,6.91,1.53,Ink);
                Block(-2.75,Y,8.12,5.74,6.48,.39,Steel);
                Beam(At(-2.75,Y,8.),At(-2.75,Y,Y>10.?4.92:6.8),4.12,Seal,true);
            }
            return;
        }
        Case(1.9,0.,33.,16.,51.6,45.64,2.75,Ink);
        for(double Edge:{-1.,1.}){
            for(int J=0;J<19;++J)Block(5.3,Edge*25.94,15.+J*1.96,9.42,.55,.49,0x44484a);
            // The lug ends flush with the front of the rack bar (X 15.2).
            if(!InCarton)Block(12.015,Edge*17.,36.,6.37,3.7,4.2,Zinc);
        }
        Cap(-9.45,0.,33.,6.9,54.6,46.,3.47,Shell);
        Cap(-12.9,0.,33.,.47,52.6,44.1,2.95,0xf1f0eb);
        SunWindow(-13.19,14.9,6.1);
        SunIsolator(-2.31,27.24,20.5);
        Mark("15K",-13.26,19.1,14.1,.84,0.,Steel);
        // SUN2000-15K-MB0 manual, fig. 2-11. The two MPPTs share
        // four PV pairs. BAT1 and BAT2 have separate sockets beside PV4.
        // Route only the active PV leads back to the existing game rail.
        for(int J=0;J<6;++J)for(double Pole:{-1.,1.}){
            const bool BatteryPort=J>=4;
            const auto PinAt=SunPort(J,Pole);
            const double X=PinAt.X,Y=PinAt.Y;
            Beam(At(X,Y,10.45),At(X,Y,8.85),2.32,BatteryPort?Steel:Ink,true);
            Beam(At(X,Y,8.85),At(X,Y,7.15),1.81,Seal,true);
            Beam(At(X,Y,7.15),At(X,Y,PinAt.Z),1.51,Pole>0.?0x923625:Steel,true);
            Beam(At(X,Y,6.71),At(X,Y,6.66),Pole>0.?.87:1.04,Seal,true);
            if(!BatteryPort && J<Channels && !InCarton){
                const double Zlow=Pole>0.?3.78:5.21;
                const auto Turn=At(10.3,Y+Pole*.62,Zlow);
                const auto Bend=At(12.1,Y+Pole*.62,10.);
                Cord(At(X,Y,6.7),At(X,Y,Zlow),At(X+2.,Y+Pole*.62,Zlow),Turn,.54);
                Cord(Turn,At(12.1,Y+Pole*.62,Zlow),At(12.1,Y+Pole*.62,8.),Bend,.54);
                // Change lanes behind the housing and clear its rounded top
                // edge (Z 55.8) before turning forward to the rail socket.
                // The single curve used to cut 12 mm through that edge.
                const auto Above=At(12.1,Socket(J)+Pole,57.);
                Cord(Bend,At(12.1,Y+Pole*.62,30.),At(12.1,Socket(J)+Pole,40.),Above,.54);
                Cord(Above,At(12.1,Socket(J)+Pole,61.8),At(8.,Socket(J)+Pole,63.4),
                    At(1.,Socket(J)+Pole*.45,62.6),.54);
            }
        }
        // The fan is behind the DC bank, not a seventh terminal.
        Block(-3.78,0.,10.55,7.88,45.21,.75,Ink);
        BottomFan(4.79,0.,10.25,7.85);
        for(int N=0;N<6;++N)for(double Sign:{-1.,1.})
            Block(4.79,Sign*(5.2+N*1.1),10.02,6.95,.42,.49,Rim);
        // Drawing items 14, 6 and 5: capped 4G/WLAN-FE left of PV1,
        // narrow keyed COM beside BAT2, rectangular AC shell to its right.
        Beam(At(-3.74,-17.6,10.45),At(-3.74,-17.6,8.95),3.12,Ink,true);
        Beam(At(-3.74,-17.6,8.95),At(-3.74,-17.6,8.34),2.52,Seal,true);
        Block(-3.74,7.35,9.12,4.91,3.71,2.22,Ink);
        Block(-3.74,7.35,7.88,4.37,3.14,.47,Seal);
        Block(-3.74,7.35,7.61,2.61,.64,.12,Steel);
        Block(-3.74,15.2,9.34,6.4,8.7,2.14,Ink);
        Block(-3.74,15.2,7.95,5.86,7.83,.71,Seal);
        Beam(At(-3.74,15.2,7.68),At(-3.74,15.2,5.47),4.22,Iron,true);
        return;
    }
    if(Hybrid){
        // HIT-L-G3: shared split die-cast cabinet. The four inverter ratings
        // use the same housing; the nameplate and selected strings differ.
        const double Mid=HasPack?-17.5:0.;
        if(ShowPack){
            // The order specifies only a 10 kWh class, without a pack model.
            const double Bank=28.2;
            for(double S:{-1.,1.})Block(-1.,Bank+S*10.,4.1,27.,4.,2.2,Carbon);
            for(int J=0;J<2;J++){
                const double Z=17.1+J*24.1;
                Case(-1.,Bank,Z,27.5,31.,23.7,1.9,Pearl);
                Cap(-14.65,Bank,Z,1.1,29.,20.8,1.65,0xc0c6c7);
                Cap(-15.27,Bank,Z+6.6,.64,15.,3.55,1.07,Screen);
                for(int N=0;N<5;N++)Block(-15.62,Bank-4.8+N*2.35,Z+6.6,.16,1.32,.42,Ready?Light:Iron);
                for(double S:{-1.,1.})Block(-1.,Bank+S*15.46,Z+2.,13.,.58,2.4,Carbon);
            }
        }
        if(!Ready)return;
        #include "SolarHitG3.inl"
        return;
    }
    const double Base=FootZ;
    if(ShowPack && !Sample && Id!=16){
        const double Foot=Id==7 || Id==16?10.:Id==solar::Flow2400::id?12.:Id==3?14.:17.;
        Shift=0.;
        for(double S:{-1.,1.})for(double J:{-1.,1.}){
            // The shallower BP2700 aligns with the Solarbank 4 front edge.
            // Keep each foot within the common footprint of both packs.
            const double PadX=(Id==4?-5.9:-2.)+J*8.2;
            Beam(At(PadX,S*Foot,Plinth),At(PadX,S*Foot,Base+.32),3.2,Carbon,true);
        }
        Shift=Lift;
    }
    #include "SolarSideStorage.inl"
    auto StreamRear=[&](double Spacing,double Lower){
        const auto Grid=StreamSocket(Id);
        const double Rear=Grid.X-.88,Upper=Base+Grid.Z;
        const bool Ultra=Id==7;
        Beam(At(Rear-.37,Grid.Y,Upper),At(Rear+.64,Grid.Y,Upper),3.7,Carbon,true);
        Beam(At(Rear+.64,Grid.Y,Upper),At(Grid.X,Grid.Y,Upper),2.87,Seal,true);
        if(Ultra){
            const auto Parallel=StreamSocket(Id,true);
            Beam(At(Rear-.37,Parallel.Y,Upper),At(Rear+.64,Parallel.Y,Upper),3.7,Carbon,true);
            Beam(At(Rear+.64,Parallel.Y,Upper),At(Parallel.X,Parallel.Y,Upper),2.87,Seal,true);
            Block(Rear-.04,0.,Upper,.53,21.2,5.91,Carbon);
            for(double Y:{-3.1,3.1}){
                Block(Rear+.22,Y,Upper,.21,5.99,5.74,Steel);
                for(double A:{-1.,1.})for(double B2:{-1.,1.})
                    Beam(At(Rear+.31,Y+A*2.38,Upper+B2*2.3),At(Rear+.46,Y+A*2.38,Upper+B2*2.3),.47,Seal,true);
                Beam(At(Rear+.30,Y,Upper),At(Rear+.64,Y,Upper),5.24,Seal,true);
                Block(Rear+.67,Y,Upper+2.35,.49,3.8,.59,Carbon);
                Block(Rear+.69,Y,Upper-2.11,.41,1.9,.63,Carbon);
            }
            Block(Rear+.31,0.,Upper+2.87,.67,3.3,.83,Seal);
            Block(Rear+.68,0.,Upper+2.87,.11,2.38,.26,Steel);
            for(int I=-9;I<=9;++I){
                Block(Rear+.36,1.23*I,Base+18.74,.81,.34,10.43,Graphite);
                Block(Rear+.36,1.23*I,Base+30.76,.81,.34,12.21,Graphite);
            }
            for(double Y:{-11.12,11.12})for(double H:{15.4,24.3,33.})
                Beam(At(Rear,Y,Base+H),At(Rear+.87,Y,Base+H),1.11,Carbon,true);
            Block(Rear+.56,0.,Lower-2.22,1.51,24.48,.41,Seal);
        }else{
            // The appliance socket is on the right, behind the handle.
            const double X=Rear-4.7;
            Block(X,14.68,Base+31.8,7.7,.34,20.2,Seal);
            Block(X,14.91,Base+31.5,6.9,.33,15.4,Graphite);
            Block(X,15.11,Base+24.3,2.6,.19,.6,Carbon);
            Beam(At(X-2.95,15.,Base+38.9),At(X+2.95,15.,Base+38.9),.61,Carbon,true);
            Beam(At(X,14.74,Base+40.3),At(X,15.19,Base+40.3),.89,Steel,true);
            for(int I=0;I<5;I++)Block(X,14.78,Base+10.4+I*1.8,5.9,.25,.6,Graphite);
        }
        // Paired flying leads rise from the cable glands. The Ultra also
        // has a transverse retaining comb. No change to the priced rail.
        for(int J=0;J<Channels;++J){
            const double Y=(Ultra?1.5-J:J-1.5)*Spacing;
            const bool Used=Ready && UsedInput(J);
            const auto Join=At(Rear+3.63,Y,Lower+3.45);
            Block(Rear+.17,Y,Base+3.2,1.1,Ultra?3.5:4.9,2.22,Carbon);
            for(double S:{-1.,1.}){
                const double U=Y+S*(Ultra?1.63:1.2),Tip=Lower+(Ultra?S*.5:0.);
                const double L=Rear+.63;
                Beam(At(L,U,Base+3.37),At(L,U,Tip-6.02),.62,Carbon,true);
                Beam(At(L,U,Tip-6.16),At(L,U,Tip),1.57,Carbon,true);
                Beam(At(L,U,Tip-5.73),At(L,U,Tip-5.15),1.72,Seal,true);
                Beam(At(L,U,Tip-.69),At(L,U,Tip),1.79,Seal,true);
                if(Used){
                    const auto End=At(L,U,Tip+1.25);
                    Beam(At(L,U,Tip-.04),End,1.4,Carbon,true);
                    Cord(End,At(L,U,Tip+2.66),At(Rear+3.63,Y+S*.58,Lower+1.7),
                        Join+Rot.RotateVector({0.,S*.22,0.}),.57,3);
                }else Beam(At(L,U,Tip),At(L,U,Tip+.14),1.21,Graphite,true);
            }
            if(Used){
                const auto Up=Rot.RotateVector(FVector::UpVector);
                Beam(Join-Up*.28,Join+Up*.69,1.27,Seal,true);
                Jumper(J,Join,Join+Up*5.);
            }
        }
    };
    if(ShowPack && Id==16){
        StreamShell(At(0.,0.,Base),Rot,false);
        Mark("ECOFLOW",-16.18,-6.75,Base+45.65,1.46,1.9/6.5,White);
        const auto Rake=Rot*FQuat(FVector::RightVector,std::atan2(1.9,6.5));
        Part(At(-16.05,5.1,Base+45.65),{.2,6.11,2.51},Screen,Rake);
        Part(At(-16.17,5.1,Base+45.65),{.12,5.32,1.72},Carbon,Rake);
        for(int I=-2;I<=2;++I)Part(At(-16.25,5.1+I*.93,Base+45.65),{.09,.61,1.07},Light,Rake);
        const auto Key=At(-16.,10.82,Base+45.65),Normal=Rake.RotateVector(FVector::ForwardVector);
        Beam(Key+Normal*.18,Key-Normal*.23,2.11,Seal,true);
        Beam(Key-Normal*.21,Key-Normal*.34,1.69,Light,true);
        Beam(Key-Normal*.32,Key-Normal*.4,1.28,Carbon,true);
        Part(Key-Normal*.44,{.09,.14,.62},Light,Rake);
        StreamRear(6.37,Base+12.42);
        return;
    }
    if(ShowPack && Solix){
        // SOLIX 3: horizontal light bar at the waist. SOLIX 4: a dark
        // trapezoidal glass brow above the two-tone aluminium cover.
        const bool Four=Id==4;
        const double H=FSolixPort::height(Id), Top=Base+H, Front=Four?-17.55:-15.25;
        const double Depth=Four?30.5:25.4, Rear=Front+Depth, EdgeX=Front+1.52;
        const double Belt=Base+H*(Four?.764:.571), Left=Belt-(Four?0.:1.26), Right=Belt+(Four?0.:1.26);
        const double Upper=Top-Right,Lower=Left-Base;
        const int UpperTone=Four?0x0d1118:0x8c8d91,LowerTone=Four?0x797b80:0x494b50;
        Block((EdgeX+Rear)*.5,0.,Base+H*.5,Rear-EdgeX,45.3,H,Steel);
        // Low-profile rear sink, finger wells under the top rails and rubber
        // end stops. The scallop stays dark when viewed from above.
        for(int J=-10;J<=10;J++)Block(Rear-.21,J*1.94,Base+H*.5,1.1,.51,H-.59,Carbon);
        Block((EdgeX+Rear)*.5,0.,Top+.035,Rear-EdgeX-.1,36.98,.08,Carbon);
        Block((EdgeX+Rear)*.5,0.,Top+.10,Rear-EdgeX-.67,36.31,.11,0x75797f);
        Block(EdgeX+.38,0.,Base+.32,.94,44.1,.59,Carbon);
        Block(EdgeX+.55,0.,Top-.061,1.13,44.04,.24,Steel);
        for(double S:{-1.,1.}){
            const double Reach=Four?18.6:17.2;
            const double Center=EdgeX+Reach*.5;
            Block(Center,S*22.78,Base+(H-7.18)*.5,Reach,.43,H-7.36,Steel);
            Block(Center,S*22.65,Top-4.91,Reach-.21,.19,4.88,Seal);
            Block(Center,S*22.89,Top-6.99,Reach,.49,.42,Carbon);
            Block(Center,S*22.75,Top-2.03,Reach,.54,2.36,Carbon);
            Beam(At(EdgeX+.26,S*22.61,Top-3.41),At(EdgeX+Reach-.26,S*22.61,Top-3.41),.96,Carbon,true);
            Block(Center,S*20.8,Top-.33,Reach,4.5,.9,Carbon);
            for(double K:{-1.,1.})
                Block(Center,S*20.8+K*1.44,Top+.15,Reach-.42,.21,.17,Steel);
            Block(Rear-3.14,S*22.61,Base+H*.5,6.14,.96,H-.5,Four?Carbon:Steel);
            Block(EdgeX+Reach+.11,S*22.82,Base+H*.5,.34,.45,H-.32,Carbon);
        }
        // The two pressed panels fold away from the glass. The thin hems sit
        // on the same slopes and hide the subdivision at each diagonal seam.
        auto Plane=[&](double A,double End,double Y,double W,int Tone,bool Above){
            const double Rise=End-A;
            const double Gradient=Above?1.52/Upper:-1.52/Lower;
            const double MidZ=(End+A)*.5;
            const double MidX=Front+Gradient*(MidZ-(Above?Right:Left));
            Part(At(MidX,Y,MidZ),{.29,W,Rise*FMath::Sqrt(1.+Gradient*Gradient)+.054},Tone,
                Rot*FQuat(FVector::RightVector,FMath::Atan(Gradient)));
        };
        constexpr double Inner=16.5;
        Plane(Base,Left,0.,2.*Inner,LowerTone,false);
        Plane(Right,Top,0.,2.*Inner,UpperTone,true);
        if(!Four)Block(Front,0.,Belt,.36,Inner*2.,2.52,Screen);
        constexpr int Returns=10;
        // Adjacent strips share their exact edge. The side return is
        // measured along the fold, not across the frontal projection.
        constexpr double StripWidth=6.5/Returns;
        const double FoldWidth=std::hypot(6.5,1.52)/Returns;
        for(double S:{-1.,1.}){
            for(int J=0;J<Returns;J++){
                const double U=(J+.5)/Returns,Y=S*(Inner+6.5*U);
                const double A=Left-Lower*U, End=Right+Upper*U;
                Plane(Base,A,Y,StripWidth,LowerTone,false);
                Plane(End,Top,Y,StripWidth,UpperTone,true);
                Part(At(Front+1.52*U,Y,(A+End)*.5),{.29,FoldWidth,End-A+.061},0x6b6d72,
                    Rot*FQuat(FVector::UpVector,-S*FMath::Atan(1.52/6.5)));
            }
            for(bool Above:{false,true}){
                const double Direction=Above?1.:-1., Rise=Above?Upper:Lower;
                const double Slope=FMath::Atan(Direction*1.52/Rise);
                const double Height=std::hypot(1.52,Rise);
                const auto Seam=Rot*FQuat(FVector::RightVector,Slope)*
                    FQuat(FVector::ForwardVector,-S*Direction*std::atan2(6.5,Height));
                Part(At(Front+.62,S*(Inner+3.25),(Above?Right:Left)+Direction*Rise*.5),
                    {.19,.83,std::hypot(6.5,Height)-.23},Above?UpperTone:LowerTone,Seam);
            }
        }
        const double Grade=Four?-1.52/Lower:1.52/Upper;
        const double LabelZ=Four?Left-3.65:Right+5.68;
        const double LabelX=Front+Grade*(LabelZ-(Four?Left:Right))-.24;
        Mark("ANKER",LabelX,0.,LabelZ,2.29,Grade,White);
        Mark("S O L I X",LabelX-Grade*2.49,0.,LabelZ-2.49,1.22,Grade,White);
        const double ModelZ=Base+2.11,ModelX=EdgeX-2.11*1.52/Lower-.19;
        Mark(Four?"SOLARBANK 4":"SOLARBANK 3",ModelX,0.,ModelZ,.78,-1.52/Lower,Silver);
        const double BadgeX=ModelX+.95*1.52/Lower;
        Block(BadgeX,0.,ModelZ-.95,.10,2.8,.8,Silver);
        Mark("PRO",BadgeX-.12,0.,ModelZ-.95,.56,-1.52/Lower,Graphite);
        const double LampZ=Four?Belt+1.51:Belt;
        const double LampX=Front+(Four?1.52*1.51/Upper:0.)-.25;
        Block(LampX,0.,LampZ,.18,25.,.43,Powered?Blue:Screen);
        Block(LampX-.074,0.,LampZ,.14,22.,.32,Light);
        for(double S:{-1.,1.}){
            const double Z=Four?Belt+4.35:Belt;
            const double X=Front+(Four?1.52*4.35/Upper:0.)-.17;
            Disk(X,S*15.07,Z,.094,1.41,Light);
            Disk(X-.075,S*15.07,Z,.10,1.09,Screen);
            if(S<0.)Block(X-.18,S*15.07,Z+.34,.09,.15,.65,Light);
            else Disk(X-.18,S*15.07,Z,.08,.28,Light);
            if(!Four)Block(X-.15,S*15.07,Z-1.06,.08,.8,.14,Light);
            if(Four){
                const auto Faceplate=Rot*FQuat(FVector::RightVector,FMath::Atan(1.52/Upper));
                Mark(S<0.?"PV":"AC",X-.12,S*9.45,Z+1.17,.54,1.52/Upper,Silver);
                for(int J=0;J<4;J++)
                    Part(At(X-.12,S*(6.13+J*1.15),Z),{.14,.66,.86},Powered?White:Screen,Faceplate);
                Part(At(X-.12,S*1.12,Z),{.14,1.64,.35},Light,Faceplate);
            }
        }
        // In the box the sockets are capped. Installed leads are drawn once
        // by Harness or the moving hand, exactly at these mating surfaces.
        const double PanelX=FSolixPort::axis(Id);
        const double Mid=(FSolixPort::row(Id,0)+FSolixPort::row(Id,3))*.5;
        Block(PanelX,-23.08,Base+Mid,6.42,.39,FSolixPort::row(Id,0)-FSolixPort::row(Id,3)+3.46,Carbon);
        for(int J=0;J<Channels;++J){
            const double Z=Base+FSolixPort::row(Id,J);
            int Supply=-1;
            if(Ready && RailStation>=0 && (!Sample || !InCarton)){
                for(int I=0;I<B.count;++I)
                    if(B.stationFor(I)==RailStation && B.inputFor(I)==J && solar::routing::tail(B,B.lines[I].port)){
                        Supply=I;
                        break;
                    }
            }
            for(int Pole:{-1,1}){
                const double X=PanelX+FSolixPort::separation*Pole;
                Beam(At(X,-23.15,Z),At(X,-24.29,Z),2.02,Seal,true);
                Beam(At(X,-24.27,Z),At(X,FSolixPort::face,Z),1.73,Pole>0?0x9b4436:Steel,true);
                if(Supply<0){
                    Beam(At(X,-24.6,Z),At(X,-25.34,Z),1.61,Carbon,true);
                    Beam(At(X,-25.31,Z),At(X,-25.42,Z),1.09,Seal,true);
                }else Beam(At(X,-24.59,Z),At(X,-24.63,Z),1.13,Seal,true);
            }
        }

        // E2700 Pro p. 6 and E5000 Pro p. 6: only generation four
        // has a separate communications collar and low relief valve.
        const double GroundZ=Base+H*.119;
        const double EarthX=PanelX+(Four?1.6:0.);
        Beam(At(EarthX,-23.,GroundZ),At(EarthX,-23.32,GroundZ),1.5,Silver,true);
        Beam(At(EarthX,-23.32,GroundZ),At(EarthX,-23.68,GroundZ),.85,Iron,true);
        if(Four){
            Beam(At(PanelX-1.2,-23.,GroundZ),At(PanelX-1.2,-23.52,GroundZ),2.,Carbon,true);
            Beam(At(PanelX-1.2,-23.52,GroundZ),At(PanelX-1.2,-23.76,GroundZ),1.6,Steel,true);
            const double DataZ=Base+H*.661,ValveZ=Base+H*.223;
            Beam(At(Rear-3.4,22.,DataZ),At(Rear-3.4,23.8,DataZ),2.6,Carbon,true);
            Block(Rear-3.4,23.83,DataZ,1.4,.11,1.,Silver);
            Block(Rear-3.4,23.9,DataZ,1.2,.09,.8,Seal);
            Beam(At(Rear-3.4,22.4,ValveZ),At(Rear-3.4,23.3,ValveZ),5.2,Steel,true);
            Beam(At(Rear-3.4,23.3,ValveZ),At(Rear-3.4,23.5,ValveZ),4.4,Carbon,true);
            for(int J=-3;J<=3;++J)
                Block(Rear-3.4,23.57,ValveZ+.5*J,3.7-.16*J*J,.16,.2,Steel);
        }else{
            for(int I=-6;I<=6;++I)for(double C:{.165,.866})
                Block(Rear-3.4+I*.4,23.12,Base+H*C,.10,.08,H*(C<.5?.22:.14),SlateGrey);
            Beam(At(Rear-3.4,23.,Base+H*.556),At(Rear-3.4,23.31,Base+H*.556),.6,Silver,true);
        }
        for(double Z:{Base+H*(Four?.478:.385),Base+H*(Four?.847:.692)}){
            Beam(At(Rear-3.4,22.,Z),At(Rear-3.4,23.5,Z),4.79,Carbon,true);
            Beam(At(Rear-3.4,23.5,Z),At(Rear-3.4,23.9,Z),3.89,Seal,true);
            Block(Rear-3.4,23.66,Z+2.17,3.98,.83,.66,Carbon);
            Block(Rear-3.4,23.87,Z-1.76,1.31,.37,.44,Steel);
        }
        return;
    }
    if(ShowPack && Id==3){
        // ZDA2503. The 392.7 mm width includes the rails, as in the
        // comparison model. Bare casting and terminal offsets are estimates.
        const double JointZ=Base+17.31,Half=17.75;
        Case(-1.,0.,Base+8.65,23.63,2.*Half,17.3,1.04,0x9fa1a8);
        Block(-12.82,0.,Base+11.8,.12,33.41,.19,Steel);
        Mark("SOLARFLOW",-12.92,0.,Base+3.09,.77,0.,White);
        for(double S:{-1.,1.}){
            Block(-1.,S*Half,JointZ-1.6,10.6,.47,1.75,Carbon);
            for(double A:{-1.,1.})Block(-1.+A*4.47,S*18.6925,JointZ-1.6,1.6,1.885,1.91,0x209d91);
            Block(-1.,S*19.335,JointZ-1.6,10.42,.60,1.91,0x209d91);
            Block(8.27,S*Half,JointZ-1.6,4.7,.44,3.38,Steel);
            Block(10.47,S*(Half+.86),JointZ-1.6,.38,1.72,3.38,Steel);
            for(double A:{-1.,1.})Disk(10.38,S*(Half+.86),JointZ-1.6+.81*A,.21,.56,Seal);
        }
        Block(-1.,11.91,Base+.06,5.1,5.3,.17,Graphite);
        Beam(At(-1.,11.91,Base+.12),At(-1.,11.91,Base-.07),3.7,Seal,true);
        if(!Ready)return;
        Case(-1.,0.,JointZ+4.25,23.63,2.*Half,8.48,1.,0xb7b9be);
        Case(-1.,0.,JointZ+8.5,23.7,35.9,1.11,.53,0xbcbec4);
        Block(-1.,0.,JointZ+.14,23.8,36.4,.64,Steel);
        Cap(-12.91,0.,JointZ+4.2,.48,10.5,2.98,1.46,Screen);
        for(int J=0;J<5;J++)Block(-13.19,-1.7+.85*J,JointZ+4.2,.08,.51,.81,Light);
        Mark("ZENDURE",-12.94,-11.,JointZ+4.2,.84,0.,Steel);
        Disk(-12.75,12.1,JointZ+4.2,.53,2.,Iron);
        Disk(-13.27,12.1,JointZ+4.2,.1,1.56,Alloy);
        for(double S:{-1.,1.})for(int I=0;I<5;I++)
            Block(-1.,S*(16.38-I*.49),JointZ+9.07,18.1,.14,.08,Steel);
        // Manual §6.2: two 2x2 PV banks flank a flat radio cover and a
        // capped DC fan socket. Each horizontal pair feeds one rail jacket.
        const double Row=JointZ+4.25;
        for(double X:{4.9,-7.5})Block(X,Half,Row,5.85,.32,5.61,Seal);
        for(int J=0;J<4;++J){
            const double X=J<2?4.9:-7.5,Z=Row+(J%2?-1.35:1.35);
            Beam(At(X-1.4,Half+.12,Z),At(X-1.4,Half+1.57,Z),1.81,Carbon,true);
            Beam(At(X-1.4,Half+1.55,Z),At(X-1.4,Half+1.88,Z),1.48,Seal,true);
            if(J<Channels){
                Lead(J,X+1.4,Half+.12,Z,7.3+J);
                if(!InCarton)Cord(At(X-1.4,Half+1.88,Z),At(X-1.4,Half+3.24,Z),
                    At(X+.16,Half+3.02,Z),At(X+1.4,Half+3.02,Z),.53,5);
            }else Beam(At(X+1.4,Half+.12,Z),At(X+1.4,Half+1.88,Z),1.81,Carbon,true);
        }
        Block(-2.1,Half+.21,Row,4.6,.56,4.32,Graphite);
        Block(-2.1,Half+.53,Row,4.11,.15,3.84,Silver);
        for(double A:{-1.,1.})for(double S:{-1.,1.})
            Beam(At(-2.1+A*1.71,Half+.6,Row+S*1.58),At(-2.1+A*1.71,Half+.74,Row+S*1.58),.37,Carbon,true);
        Beam(At(1.11,Half-.08,Row),At(1.11,Half+.87,Row),1.77,Steel,true);
        Beam(At(1.11,Half+.87,Row),At(1.11,Half+1.07,Row),1.2,Seal,true);
        Block(-7.1,-Half,Row,6.52,.46,6.45,Steel);
        Beam(At(-7.1,-Half-.17,Row),At(-7.1,-Half-1.38,Row),5.58,Silver,true);
        Block(-7.1,-Half-.68,Row+2.86,4.27,1.31,.59,Carbon);
        Beam(At(3.9,-Half+.13,Row),At(3.9,-Half-1.55,Row),3.49,Carbon,true);
        Beam(At(3.9,-Half-1.55,Row),At(3.9,-Half-1.8,Row),2.71,Seal,true);
        return;
    }
    if(ShowPack && Id==7){
        // STREAM Ultra EU, Appearance 1–6. Leave open pockets in the two
        // cheeks below the grip lips. The smooth top has a rear hood seam.
        constexpr int Shell=0x323336;
        const double FaceZ=Base+21.79,GripZ=Base+37.3;
        Block(-1.6,0.,Base+21.81,26.8,20.5,43.42,Carbon);
        Block(-1.6,0.,Base+17.05,23.6,25.5,34.1,Shell);
        Block(-1.6,0.,Base+42.01,23.6,25.5,3.02,Shell);
        Block(-12.475,0.,GripZ,1.85,25.5,6.4,Shell);
        Block(5.025,0.,GripZ,10.35,25.5,6.4,Shell);
        Block(-1.6,0.,Base+43.71,25.2,23.6,.78,Shell);
        Block(.47,0.,Base+44.09,.21,22.4,.05,Seal);
        for(double S:{-1.,1.}){
            for(double X:{-13.4,10.2})
                Beam(At(X,S*11.15,Base),At(X,S*11.15,Base+43.52),3.2,Shell,true);
            Block(-5.85,S*10.25,GripZ,11.4,.10,6.4,Seal);
            Beam(At(-10.56,S*11.73,GripZ+2.42),At(-1.14,S*11.73,GripZ+2.42),1.72,Graphite,true);
            Block(-5.85,S*11.50,GripZ-3.18,10.96,2.37,.11,SlateGrey);
            Block(.47,S*12.75,Base+21.76,.18,.09,43.41,Seal);
        }
        // Removable silver panel, reveal, dark power key over the gold
        // insert and a long status lens BELOW the key. Retain the live tint.
        Cap(-14.76,0.,FaceZ,1.36,24.2,41.93,2.05,Seal);
        Cap(-15.39,-.9,FaceZ,.76,22.03,41.43,2.06,Steel);
        Cap(-15.75,-.9,FaceZ,.27,21.64,41.11,1.85,Silver);
        Block(-15.47,10.85,FaceZ,.16,1.25,39.12,Graphite);
        Block(-15.59,10.85,Base+33.76,.16,.68,2.99,0xc9a66c);
        Block(-15.63,10.85,Base+36.70,.29,.72,3.04,Seal);
        Block(-15.8,10.85,Base+36.70,.10,.41,2.72,Steel);
        Block(-15.61,10.85,Base+14.73,.19,.68,20.90,SlateGrey);
        Block(-15.74,10.85,Base+14.73,.12,.26,19.71,Ready?Light:Steel);
        auto VerticalLogo=[&](double X,double Y,double Z){
            return At(X,-10.13+Z,Base+35.28-Y);
        };
        DeviceLettering(VerticalLogo,"ECOFLOW",-15.96,0.,0.,1.04,0.,Rim);
        if(!Ready)return;
        StreamRear(6.52,Base+11.33);
        return;
    }
    if(ShowPack && (Id==5 || Id==6)){
        // X contains its PV stage. On the AC version the paired HMS sits
        // above the pack on the same upright, not inside the battery shell.
        const double CenterZ=Base+18.36;
        Case(-2.,0.,CenterZ,19.9,52.,36.7,1.61,Carbon);
        Cap(-11.98,0.,CenterZ-4.9,.92,51.25,26.31,1.2,0xb4bdc6);
        Disk(-12.43,0.,CenterZ-4.,.1,6.78,Pearl);
        Mark("H",-12.63,0.,CenterZ-4.,3.68,0.,Silver);
        Mark("HOYMILES",-12.62,0.,CenterZ-9.76,1.19,0.,White);
        for(int I=-6;I<=6;++I)Block(-2.+I*1.4,0.,Base+36.42,.61,49.6,.59,Graphite);
        for(double S:{-1.,1.}){
            Block(-2.,S*25.96,CenterZ+11.,17.24,.35,6.21,Seal);
            for(double K:{-1.,1.})Beam(At(-2.+K*7.8,S*25.84,Base+34.8),At(-2.+K*7.8,S*26.32,Base+34.8),.8,Iron,true);
            for(int J=0;J<10;J++)Block(7.5-J*1.21,S*26.15,CenterZ-3.,.33,.41,20.,Rim);
        }
        if(!Ready)return;
        Cap(-12.,0.,CenterZ+13.,.84,51.,9.48,1.12,0x35383e);
        for(double S:{-1.,1.}){
            Disk(-12.41,S*10.48,CenterZ+13.,.14,.65,Light);
            for(int J=0;J<4;J++)Block(-12.52,S*(5.+J*1.19),CenterZ+13.,.14,.55,.72,White);
        }
        // Segmented screen at rest. Do not invent a state of charge.
        for(double K:{-1.,1.}){
            Block(-12.49,K*1.1,CenterZ+13.,.11,1.37,.23,Light);
            Beam(At(-7.3+K*1.18,26.,CenterZ+11.),At(-7.3+K*1.18,26.45,CenterZ+11.),.74,Seal,true);
        }
        // Right cheek: backup, grid, fan, data connector, pressure valve.
        if(Id==6 && !Sample){
            // HiBattery 4020 AC, manual §4.1. Open flap above the dedicated
            // microinverter socket. The neighbouring grid outlet stays free.
            Block(-7.32,28.27,CenterZ+13.28,4.21,3.94,.39,Graphite);
            Beam(At(-7.32,26.,CenterZ+11.),At(-7.32,26.57,CenterZ+11.),3.96,Carbon,true);
        }else Block(-7.32,26.25,CenterZ+11.,4.21,.39,3.98,Graphite);
        Block(-7.32,26.5,CenterZ+13.01,3.78,.52,.57,Steel);
        for(int J=0;J<3;++J){
            const double X=-2.83+3.46*J;
            Beam(At(X,25.9,CenterZ+11.),At(X,26.81,CenterZ+11.),J==1?2.16:2.86,Seal,true);
            Beam(At(X,26.81,CenterZ+11.),At(X,26.91,CenterZ+11.),1.56,Steel,true);
            if(J)Block(X,26.88,CenterZ+12.,.62,.28,.97,Graphite);
        }
        Beam(At(-2.,25.86,CenterZ+5.33),At(-2.,26.84,CenterZ+5.33),3.39,Seal,true);
        Beam(At(-2.,26.84,CenterZ+5.33),At(-2.,26.98,CenterZ+5.33),2.68,Steel,true);
        if(Id==5){
            // X only, §2.1: four staggered pairs on the left.
            for(int J=0;J<4;++J){
                for(double Pole:{-1.,1.}){
                    const double X=-7.1+3.4*J-.4*Pole;
                    const double H=CenterZ+11.57+Pole*1.24;
                    Beam(At(X,-25.9,H),At(X,-27.15,H),1.69,Seal,true);
                    Beam(At(X,-27.15,H),At(X,-27.49,H),1.57,Pole>0.?0x923625:Steel,true);
                    if(InCarton || J>=Channels || !UsedInput(J))continue;
                    const double Y=-31.-J*1.31+Pole*.35;
                    const auto Corner=At(X,Y,H+4.);
                    Cord(At(X,-27.49,H),At(X,Y,H),At(X,Y,H+2.),Corner,.52);
                    Cord(Corner,At(X,Y,61.),At(1.,Socket(J)+Pole*1.25,60.),
                         At(1.,Socket(J)+Pole*.46,62.6),.52);
                }
            }
            return;
        }
    }
    // The AC bundle has a separate HMS line and its own foam recess.
    if(!Ready || !Micro || (InCarton && Id==6))return;
    if(NEP)
    {
        // EU BDM-600X, 227 × 132 × 50 mm. The small service loops are
        // illustrated in rack coordinates, shared by the hands and leads.
        constexpr double FaceX=-5.15,Half=11.35;
        // The 132 mm packing height includes the two open strap slots.
        // The 106 mm casting and lead exits share the Web mounting datum.
        constexpr double Centre=42.4;
        Cap(-2.825,0.,Centre,4.65,22.7,10.6,.72,0xb6bcbf);
        // EU 600X front: two aluminium fields with a narrow darker
        // division, a small inspection lens at left and the red wordmark.
        Cap(FaceX+.04,4.47,Centre,.26,13.27,10.32,.48,0xd8dbdb);
        Cap(FaceX+.04,-7.2,Centre,.26,7.89,10.32,.48,0xc0c5c6);
        Block(FaceX-.04,-2.72,Centre,.24,1.08,10.58,0x878d91);
        for(double K:{-1.,1.})Block(FaceX-.15,-2.72+K*.46,Centre,.1,.11,10.4,0xadb3b5);
        for(int J=0;J<17;++J){
            const double Y=-10.64+J*.43;
            if(std::abs(Y+8.29)<1.17){
                for(double S:{-1.,1.})Block(FaceX-.15,Y,Centre+S*2.9,.13,.28,3.6,0xd4d8da);
            }else Block(FaceX-.15,Y,Centre,.13,.28,9.4,0xd4d8da);
        }
        Block(-.81,0.,48.1,.48,13.2,1.8,Carbon);
        Block(-.81,0.,49.65,.48,7.3,1.3,Carbon);
        for(double S:{-1.,1.})
        {
            if(!Sample)Block(8.02,S*7.31,44.,17.08,1.56,2.1,Iron);
            Block(-.81,S*5.55,49.65,.48,2.1,1.3,Carbon);
            Pin(-1.06,S*4.7,48.3,.56);
            for(double T:{-1.,1.})Pin(FaceX-.12,S*10.83,Centre+T*4.5,.49);
        }
        Mark("NEP",FaceX-.23,4.37,Centre+.28,2.96,0.,0xac2726);
        Disk(FaceX-.11,-8.29,Centre,.12,1.14,Seal);
        Disk(FaceX-.22,-8.29,Centre,.1,.69,Light);
        Mark("BDM 600X",FaceX-.14,4.37,39.38,.67,0.,0x60676a);
        for(int J=0;J<Channels;++J)
        {
            const solar::routing::HMSTail Jack{Id,J,0.};
            const double S=Jack.sign();
            const auto Out=Rot.RotateVector(FVector::RightVector)*S;
            for(int K:{-1,1})
            {
                // BDM-600X DE sheet p. 1. Four short PV connectors on
                // the right. Keep the existing terminal poses on the rack.
                const double GlandY=4.7+J*3.8+S*K*.9;
                const auto End=At(-3.,Jack.face(K)-S*(InCarton?1.95:0.),Jack.z(K)-(InCarton?1.06:0.));
                const auto Tail=End-Out*HMSLength(K>0);
                Beam(At(-3.92,GlandY,37.22),At(-3.92,GlandY,35.45),1.25,Seal,true);
                Beam(At(-3.92,GlandY,35.52),At(-3.92,GlandY,35.21),1.04,K>0?0xa03223:Iron,true);
                const double Lane=K>0?-5.31:-2.95;
                const auto Turn=At(Lane,S*11.51,33.02+K*.91);
                Cord(At(-3.92,GlandY,35.25),At(-3.92,GlandY,34.+K*.72),Turn-Out*(J?.88:4.),Turn,.58,8);
                Cord(Turn,Turn+Out*1.22,Tail-Out*1.23+Rot.RotateVector({Lane+3.,0.,0.}),Tail,.58,8);
                HMSConnector(End,Out,Rot.RotateVector(FVector::UpVector),K>0,K>0);
            }
        }
        // Twin AC leads and antenna on the left. The capped second end
        // is stowed behind the PV tails, outside their insertion path.
        for(double Y:{-10.23,-8.21}){
            Beam(At(-1.68,Y,37.22),At(-1.68,Y,34.35),1.75,Seal,true);
            Beam(At(-1.68,Y,34.51),At(-1.68,Y,34.12),1.44,Carbon,true);
        }
        Beam(At(-1.68,-5.7,37.22),At(-1.68,-5.7,33.12),1.43,Seal,true);
        Beam(At(-1.68,-5.7,33.16),At(-1.68,-5.7,32.82),1.13,Carbon,true);
        Cord(At(-1.68,-8.21,34.16),At(-1.68,-8.21,29.61),
             At(-1.68,-6.18,29.61),At(-1.68,-1.7,29.61),1.04);
        Beam(At(-1.68,-1.76,29.61),At(-1.68,2.4,29.61),2.22,Seal,true);
        Beam(At(-1.68,1.96,29.61),At(-1.68,2.71,29.61),2.49,Carbon,true);
        const auto LowBend=At(-1.68,.7,26.35);
        const auto ACElbow=At(-1.,Half+1.85,38.2);
        Cord(At(-1.68,-10.23,34.16),At(-1.68,-10.23,26.35),At(-1.68,-8.,26.35),LowBend,1.04);
        Cord(LowBend,At(-1.68,11.8,26.35),At(-1.,Half+1.85,29.21),ACElbow,1.04);
        Cord(ACElbow,At(-1.,Half+1.85,44.1),At(-3.,Half+1.85,47.12),At(-3.,Half+5.23,47.12),1.04);
        Beam(At(-3.,Half+5.16,47.12),At(-3.,Half+8.28,47.12),2.22,Seal,true);
        for(int I=0;I<3;++I)Beam(At(-3.,Half+5.55+.41*I,47.12),At(-3.,Half+5.81+.41*I,47.12),2.49,Carbon,true);
        if(!Sample)
        {
            const auto Bend=At(11.,20.,43.2);
            Cord(At(-3.,Half+8.21,47.12),At(-3.,28.,47.12),At(11.,26.,46.),Bend,1.07);
            Cord(Bend,At(11.,15.,36.),At(14.,16.,16.),At(14.,16.,4.),1.07);
            Block(14.,16.,4.18,6.7,3.34,3.21,Carbon);
        }
        return;
    }
    // The 1T has one open mounting slot, a Sub-1G antenna and one PV pair.
    // The case and the wired terminals share a datum.
    const bool Quad=Id!=0 && !SingleHMS;
    // HiFlow Pro 4WB and 2WB. The folded bracket rises above the rated
    // lid and ribs. Both the bracket and the leads project from the case.
    const double Width=SingleHMS?FOneHMS::width:Quad?33.1:26.1;
    const double Depth=SingleHMS?FOneHMS::depth:Quad?3.18:2.49;
    // Both 4WB variants share a 218 mm case. The AC bundle sits above
    // the storage lid. HMSTail stays on its original datum.
    const double Height=SingleHMS?FOneHMS::height:Quad?21.8:18.;
    const double Z0=SingleHMS?FOneHMS::centre:Id==6?53.6:43.7, Top=Z0+Height*.5, Side=Width*.5;
    const double Front=-3.-Depth*.5, Back=-3.+Depth*.5;
    // Both HiFlow Pro drawings §3.2 give the hanger rise separately.
    // The Wi-Fi stub is on the left of the 4WB and right of the 2WB
    // when the AC lead is on the right. Bluetooth is on the left of both.
    const double Rise=Quad?4.298:4.5,Slot=Quad?7.323:7.6,HalfBar=Quad?10.84:10.498;
    if(SingleHMS){
        // HMS-400-1T V202402, p.1. The visible side is a plain silver
        // cover. The status lens sits in the black fins on the reverse.
        // https://www.hoymiles.com/uploadfile/1/202506/58fe515e9a.pdf
        Cap(-3.17,0.,Z0,Depth-.86,Width-.12,Height-.12,.78,Carbon);
        // Exposed stamped edge and satin-painted lid use separate surface finishes.
        Cap(Front+.24,0.,Z0,.22,Width,Height,.79,0x8e9697);
        Cap(Front+.137,0.,Z0,.147,Width-.13,Height-.13,.74,0xc4c8ca);
        for(int I=-10;I<=10;++I){
            const double Z=Z0+I*.818;
            if(I==-6 || I==-5){
                for(double S:{-1.,1.})Block(Back-.31,S*4.29,Z,.62,7.23,.33,Graphite);
            }else Block(Back-.31,0.,Z,.62,Width-(std::abs(I)==10?1.36:.52),.33,Graphite);
        }
        Disk(Back-.04,0.,Z0-.255*Height,.63,1.12,Seal);
        Disk(Back+.04,0.,Z0-.255*Height,.12,.58,Light);
        const double Plate=Back-.31;
        for(double S:{-1.,1.}){
            if(!Sample)Block((16.59+Back)*.5,S*5.7,Z0,16.61-Back,1.71,2.72,Iron);
            for(double K:{-1.,0.,1.})Pin(Front+.086,K*(Side-.92),Z0+S*(Height*.5-.47),.51);
            for(double F:{-.26,.235})Pin(Front+.086,S*(Side-.47),Z0+Height*F,.51);
            Block(Plate,S*2.9,Top+3.26,.51,4.93,1.34,Carbon);
            Block(Plate,S*2.77,Top+4.08,.51,4.65,.42,Carbon);
            Block(Plate-.23,S*4.93,Top+1.52,.62,.44,3.54,Rim);
        }
        // An open, stepped dogleg slot in the 108 mm folded tab.
        Block(Plate,0.,Top-.03,.51,10.8,.89,Carbon);
        Block(Plate,-3.2,Top+1.51,.51,4.4,2.29,Carbon);
        Block(Plate,2.625,Top+1.32,.51,5.55,1.93,Carbon);
        Block(Plate,2.92,Top+2.42,.51,4.95,.36,Carbon);
        Pin(Plate-.22,-3.,Top+2.98,.65);
        Disk(Front+.09,-4.72,Z0+.32*Height,.071,1.03,Silver);
        const double RFZ=Z0-.139*Height;
        Beam(At(-3.,Side-.12,RFZ),At(-3.,Side+.63,RFZ),1.43,Carbon,true);
        Beam(At(-3.,Side+.6,RFZ),At(-3.,Side+3.45,RFZ),1.11,Seal,true);
        Beam(At(-3.,Side+3.44,RFZ),At(-3.,Side+3.58,RFZ),.97,Carbon,true);
        Beam(At(-3.,-Side+.1,FOneHMS::ac),At(-3.,-Side-1.29,FOneHMS::ac),2.08,Seal,true);
    }else{
    Cap(-3.,0.,Z0,Depth,Width,Height,.98,Carbon);
    for(double S:{-1.,1.}){
        if(!Sample)Block((16.59+Back)*.5,S*8.15,Z0,16.61-Back,1.71,2.72,Iron);
        const double Inner=Quad?5.1:4.8;
        const double Left=Slot-.427,Right=Slot+.427;
        Block(Back,S*(Inner+Left)*.5,Top+Rise*.5-.13,.57,Left-Inner,Rise+.26,Rim);
        Block(Back,S*(HalfBar+Right)*.5,Top+Rise*.5-.13,.57,HalfBar-Right,Rise+.26,Rim);
        Block(Back,S*Slot,Top+.26,.57,1.12,.91,Rim);
        Block(Back-.13,S*(HalfBar-.47),Top+Rise-.10,.78,.82,.36,Iron);
        Pin(Back-.31,S*Slot,Top+.29,.57);
    }
    Block(Back,0.,Top+Rise-.68,.57,Slot*2.-.96,1.35,Rim);
    Block(Back-.09,0.,Top+Rise-.21,.76,Slot*2.-1.38,.36,Iron);
    Pin(Back-.29,0.,Top+Rise-.76,.7);
    const double RFSign=Quad?-1.:1.,RFZ=Z0+Height*(Quad?.361:.048);
    Beam(At(-3.,RFSign*(Side-.11),RFZ),At(-3.,RFSign*(Side+3.17),RFZ),1.19,Seal,true);
    Beam(At(-3.,RFSign*(Side+3.15),RFZ),At(-3.,RFSign*(Side+3.4),RFZ),.97,Carbon,true);
    Block(-3.,-Side-.73,Z0,1.84,1.74,2.94,Seal);
    Block(-3.93,-Side-.73,Z0,.13,1.27,2.49,Rim);
    if(Quad){
        Cap(Back+.06,0.,Z0,.24,Width-.16,Height-.13,.92,Carbon);
        for(int J=-5;J<=5;J++)if(J)
            Block(Back+.23,0.,Z0+1.48*J,.22,Width-2.67,.31,0x35373a);
        Disk(Back+.39,-9.83,Z0,.23,.95,Seal);
        Disk(Back+.45,-9.83,Z0,.07,.45,Light);
        const int Fins=26;
        for(int J=0;J<Fins;J++)
        {
            const double T=(J+.5)/Fins,Z=Z0+.92*Height*(T-.5);
            if(T>.348 && T<.87){
                for(double S:{-1.,1.})Block(Front-.14,S*(Side-1.42),Z,.44,2.38,.36,0x2d3034);
            }else Block(Front-.14,0.,Z,.44,Width-((J==0||J==Fins-1)?2.44:.74),.36,0x2d3034);
        }
        for(int J=-9;J<=9;J++)
            Block(-3.+.14,J*1.62,Top-.39,Depth-.38,.46,1.02,0x2d3034);
        for(double S:{-1.,1.})
            Block(Front-.10,S*(Side-.34),Z0,.32,.49,Height-1.27,0x2d3034);
        for(double S:{-1.,1.})for(double K:{-1.,1.})
            Pin(Front-.37,S*(Side-1.01),Z0+K*(Height*.5-.91),.54);
        // The 4WB has a broad flat black island between the side ribs.
        // Its lower bank of cooling channels continues the full width.
        // https://www.hoymiles.com/uploadfile/1/202509/52b4e946cc.pdf
        const double IslandZ=Z0+Height*.102,IslandH=Height*.464;
        Block(Front-.31,0.,IslandZ,.15,Width-5.3,IslandH,Rim);
        Block(Front-.36,0.,IslandZ,.091,Width-5.82,IslandH-.49,Carbon);
        for(double S:{-1.,1.})Pin(Front-.41,S*(Side-4.1),IslandZ+IslandH*.293,.72);
    } else {
        Cap(Front-.08,0.,Z0,.44,Width-.21,Height-.21,.83,0xc4c8ca);
        Block(Front-.31,0.,Z0,.13,Width-2.27,Height-2.29,Zinc);
        // Abbreviated, non-serialised plate. No invented certification marks.
        Block(Front-.39,-4.23,Z0+1.23,.12,11.31,5.91,Pearl);
        Block(Front-.46,-4.23,Z0+3.07,.08,10.94,1.83,Rim);
        Mark("HMS 800",Front-.55,-4.21,Z0+3.07,1.17,0.,Pearl);
        for(int J=0;J<3;++J)Block(Front-.473,-6.27,Z0+1.36-J*.82,.059,5.78-J*.37,.21,Iron);
        for(int J=0;J<6;++J)
            Block(Front-.471,-2.28+J*.54,Z0+.32,.065,J%3?.16:.26,2.31,Carbon);
        Disk(Front-.39,10.15,Z0+4.42,.09,1.95,Alloy);
        // 2WB section 3.2: light rear plate, dark finned opposite face.
        // The latter faces up in the insert. Give each rib a distinct lip
        // so the grooves survive flat lighting in the unboxing view.
        // https://www.hoymiles.com/uploadfile/1/202510/bdf425f687.pdf
        Block(Back-.04,0.,Z0,.14,Width-.54,Height-.77,Seal);
        for(int J=-7;J<=7;J++){
            const double W=Width-(std::abs(J)==7?1.54:.24);
            Block(Back+.12,0.,Z0+J*.89,.29,W,.36,0x2d3034);
            Block(Back+.255,0.,Z0+J*.89+.12,.07,W-.27,.093,SlateGrey);
        }
        Block(Back+.28,-7.75,Z0,.13,2.31,2.46,Rim);
        Disk(Back+.4,-7.75,Z0,.14,.95,Seal);
        Disk(Back+.46,-7.75,Z0,.07,.46,Light);
        for(int J=-8;J<=8;++J)
            Block(-3.+.08,J*1.39,Top-.36,Depth-.38,.37,.96,0x2d3034);
        for(double S:{-1.,1.}){
            for(int J=-1;J<=1;J++)Pin(Front-.31,J*8.7,Z0+S*(Height*.5-.54),.63);
            for(int J=-1;J<=1;J++)Pin(Front-.31,S*(Side-.55),Z0+J*(Height-2.02)*.45,.63);
        }
    }
    }
    // Each input ends on a pair of case leads. Unused inputs and samples
    // show the free housings. Only Harness / WorkHands adds a mating pair.
    for(int J=0;J<Channels;++J){
        const solar::routing::HMSTail Jack{Id,J,0.};
        const double S=Jack.sign();
        const auto Out=Rot.RotateVector(FVector::RightVector)*S;
        for(int K:{-1,1}){
            const double Z=(SingleHMS?Jack.level():Z0-Height*(Quad?.358-.144*(J%2):.273))+K*.78;
            const auto End=At(-3.,Jack.face(K)-S*(InCarton?1.95:0.),Jack.z(K)-(InCarton?1.06:0.));
            const auto Tail=End-Out*HMSLength(K>0);
            Beam(At(-3.,S*(Side-.11),Z),At(-3.,S*(Side+1.),Z),1.27,Seal,true);
            Cord(At(-3.,S*(Side+.97),Z),At(-3.,S*(Side+2.35),Z),Tail-Out*1.35,Tail,.58,5);
            HMSConnector(End,Out,Rot.RotateVector(FVector::UpVector),K>0,K>0);
        }
    }
    // Right-hand AC tail. A stepped Flex-S3 style coupler with a key,
    // seal and strain relief replaces the old solid tapered end.
    // The short AC-bundle bracket lifts its outlet clear of the upper PV pair.
    const double ACZ=SingleHMS?FOneHMS::ac:Id==6?57.216:Z0+Height*.335;
    auto Coupling=[&](double Start,double End,double D,int Tone){
        Beam(At(-3.,Side+Start,ACZ),At(-3.,Side+End,ACZ),D,Tone,true);
    };
    Coupling(-.11,1.35,2.18,Seal);
    Coupling(1.31,6.6,1.14,Carbon);
    Coupling(6.39,7.88,1.79,Seal);
    for(int I=0;I<3;++I)Coupling(6.54+I*.39,6.78+I*.39,2.04,Carbon);
    Coupling(7.84,10.36,2.63,Carbon);
    Coupling(9.97,10.73,2.9,Seal);
    Block(-3.,Side+9.32,ACZ+1.25,1.21,2.47,.52,Rim);
    Block(-3.,Side+8.56,ACZ+1.55,1.07,.55,.16,Iron);
    Coupling(10.72,11.96,2.28,Carbon);
    if(Sample){
        Coupling(11.93,12.03,1.79,Seal);
        return;
    }
    Coupling(10.76,11.48,2.87,Carbon);
    Coupling(11.47,12.29,1.93,Seal);
    if(Id==6 && ShowPack)
    {
        const double Level=Base+18.36+11.;
        const auto Grip=At(-7.32,31.72,Level);
        Beam(At(-7.32,26.48,Level),At(-7.32,27.23,Level),3.78,Graphite,true);
        Beam(At(-7.32,27.2,Level),At(-7.32,30.54,Level),3.32,Carbon,true);
        Beam(At(-7.32,30.49,Level),Grip,1.66,Seal,true);
        // Keep the drop in front of the separate grid lead, with straight
        // strain reliefs on both plugs. Both ends move with the tower.
        const auto Bend=At(-7.32,37.7,Level+6.);
        Cord(At(-3.,Side+12.21,ACZ),At(-3.,Side+23.,ACZ),At(-7.32,37.7,ACZ-3.),Bend,1.07,14);
        Cord(Bend,At(-7.32,37.7,Level+2.6),At(-7.32,35.1,Level),Grip,1.07);
        return;
    }
    // Turn the AC lead behind the case before it drops. This keeps the
    // right-hand PV pair clear over its entire insertion stroke.
    const auto ACBack=At(12.,Side+10.,ACZ-3.);
    Cord(At(-3.,Side+12.21,ACZ),At(-3.,Side+18.,ACZ),At(12.,Side+15.,ACZ),ACBack,1.07);
    Cord(ACBack,At(12.,Side+5.,ACZ-6.),At(14.,16.,16.),At(14.,16.,4.),1.07);
    Block(14.,16.,4.18,6.7,3.34,3.21,Carbon);
}

#include "SolarBranch.inl"
#include "SolarBranchWiring.inl"
#include "SolarMicro.inl"
#include "SolarSolixWiring.inl"
