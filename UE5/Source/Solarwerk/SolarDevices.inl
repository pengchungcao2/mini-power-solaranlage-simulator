// Local frame shared by the inspection shot and the installed modules.
// The extra modules are visual envelopes, not real mounting instructions.
static double UpgradePitch(int Pack)
{
    return solar::packPitch(Pack);
}
static double UpgradeStack(const solar::Build& B,int Station)
{
    return UpgradePitch(B.stationPack(Station))*B.stationPacks(Station);
}
static double UpgradePackX(int Unit,int Pack)
{
    // Front edges remain flush even when the stores have different depths.
    if(Pack==5)return -16.9+13.35;
    if(Pack==solar::Sun500::pack)return solar::Sun500::packOffset;
    if(Pack==solar::Flow2400::pack)return solar::Flow2400::packOffset;
    if(Pack==1 || Pack==2)return (Unit==4?-17.55:-15.25)+(Pack==1?11.65:12.7);
    return -2.;
}
// In a commissioned roof-to-yard run, automatic cables share one vertical
// conduit at a clear pier between openings. Preserve the roof route, the
// entry at the foot of the rack and every hand-placed bend. This is only
// a drawing of the jacket; the saved and metered line is never changed.
void UpgradeWallDrop(const solar::Build& B,int I,solar::Wire& Line)
{
    using namespace solarpaint;
    const auto Mount=B.unitAnchor();
    if(!B.roof() || Mount.face!=solar::Face::Ground || B.lines[I].bends)return;
    const auto House=B.house();
    const double X=House.front-3.,Top=House.edgeZ-29.;
    int High=-1,Low=-1;
    for(int K=0;K<Line.size;++K){
        const auto Point=Line.points[K];
        if(std::abs(Point.x-X)>.01)continue;
        if(std::abs(Point.z-Top)<.01)High=K;
        if(High>=0 && std::abs(Point.z-3.)<.01){Low=K;break;}
    }
    if(High<0 || Low<=High)return;
    solar::Opening Panes[8];
    const int Count=B.openings(Panes);
    auto Clear=[&](double Y){
        if(std::abs(Y)>House.halfWidth-11.)return false;
        for(int K=0;K<Count;++K)
            if(std::abs(Panes[K].y-Y)<Panes[K].halfWidth()+11.)return false;
        return true;
    };
    const double Center=std::clamp(Mount.v,11.-House.halfWidth,House.halfWidth-11.);
    double Axis=Center;
    for(int N=1;N<1800 && !Clear(Axis);++N)Axis=Center+(N%2?1.:-1.)*((N+1)/2);
    if(!Clear(Axis))return;
    const int Runs=B.separateRacks() || B.groupedPV()?B.inputs():4;
    const double Lane=Axis+(B.lines[I].port-.5*(Runs-1))*1.61;
    const double Width=8.2+(Runs-4)*1.61;
    solar::Wire Sleeved;
    for(int K=0;K<=High;++K)Sleeved.add(Line.points[K]);
    Sleeved.rail=Line.rail;
    Sleeved.add({X,Lane,Top});
    Sleeved.add({X,Lane,3.});
    for(int K=Low;K<Line.size;++K)Sleeved.add(Line.points[K]);
    if(!Sleeved.valid)return;
    Line=Sleeved;
    for(int K=0;K<I;++K)if(!B.lines[K].bends)return;
    // Galvanised cover, return flanges, saddle straps and a floor elbow.
    const double Mid=(Top+3.)*.5;
    Box(X+.53,Axis,Mid,4.95,Width,Top-3.,0x8e9697);
    Box(X-2.03,Axis,Mid,.38,Width-.43,Top-3.,0xb2b9ba);
    for(double S:{-1.,1.})Box(X-1.64,Axis+S*(Width*.5-.1),Mid,1.35,.49,Top-3.,Iron);
    for(double H=18.;H<Top-8.;H+=85.){
        Box(X+.15,Axis,H,5.63,Width+1.1,1.92,Iron);
        for(double S:{-1.,1.})
            Beam({X-2.63,Axis+S*(Width*.5-.62),H},{X-2.94,Axis+S*(Width*.5-.62),H},.83,Alloy,true);
    }
    Box(X+.08,Axis,6.1,5.77,Width+2.1,10.7,Dark);
    Box(X+.08,Axis,Top-1.25,5.77,Width+2.1,5.1,Iron);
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
        Plate(-2.,S*27.65,-1.31,{35.,.75,2.5},Iron);
        for(double K:{-1.,1.}){
            const auto Stud=Center+Q.RotateVector({-2.+K*13.,S*25.55,0.});
            Beam(Stud,Stud+Q.RotateVector({0.,0.,.39}),1.37,Iron,true);
        }
    }
}
// STREAM 5000 and its store share the same side rails and silver door.
// The recess is open below the solid handle. Only the head carries glass.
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
    Plate(Rear-.72,0.,H*.5,1.44,27.7,H-1.1,Graphite);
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
        Plate(X+.4,13.44*S,H-6.28,14.26,2.62,.27,Iron);
        Plate(X+.4,14.71*S,.64,D-4.1,.19,.64,Graphite);
        Plate(X+.4,13.95*S,H-.18,D-3.19,.66,.42,CaseTone);
    }
    Plate(Front+.05,0.,.32,.19,27.8,.56,Graphite);
    Plate(X+.4,0.,H-.06,D-3.31,26.8,.18,Extension?Graphite:0x414448);
    if(Extension)return;
    // A continuous canted display above the brushed metal door.
    const double Rake=std::atan2(1.9,6.5);
    Part(Bottom+Q.RotateVector({Front+1.11,0.,Face+3.25}),
        {.39,28.5,std::hypot(1.9,6.5)},0x65696e,Q*FQuat(FVector::RightVector,Rake));
    Plate(Front+.09,0.,Face-.04,.36,28.71,.23,Graphite);
    for(double S:{-1.,1.})
        Part(Bottom+Q.RotateVector({Front+1.29,S*14.35,Face+3.25}),
             {.68,.42,std::hypot(1.9,6.5)},CaseTone,Q*FQuat(FVector::RightVector,Rake));
    for(int I=-6;I<=6;++I)Plate(Rear-.24,I*1.72,H*.55,.64,.52,19.4,Iron);
}
void UpgradeModule(FVector Bottom,FQuat Q,int Pack,bool On)
{
    using namespace solarpaint;
    const double H=UpgradePitch(Pack);
    if(H<=0.) return;
    if(Pack==5){
        StreamShell(Bottom+Q.RotateVector({3.55,0.,0.}),Q,true);
        return;
    }
    const bool HB=Pack==4, AB=Pack==3, BP=Pack==1 || Pack==2;
    const double W=HB?52.:AB?39.2:BP?46.:45.3,D=HB?19.9:AB?26.6:Pack==1?23.3:25.4;
    const int Tone=HB?0xb4bdc6:AB?0xabadb1:Pack==2?0x71777d:0x626568;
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
                for(int K=-1;K<=1;++K) Plate(0.,S*(Width*.5+.04),H-9.+K*.91,15.2,.11,.34,Alloy);
            }else{
                Plate(0.,S*(Width*.5+1.66),H-2.54,14.1,3.4,1.6,0x249b8d);
                Plate(0.,S*(Width*.5+3.32),H-2.54,9.4,.17,.54,Graphite);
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
                Plate((D*.5-1.1)*K,21.75*S,H-4.4,1.84,2.5,5.3,0x46494e);
            Plate(0.,19.8*S,H-.08,D*.69,1.85,.19,Rim);
        }
        Plate(-D*.5-.04,0.,1.64,.07,5.7,.31,Alloy);
        Plate(-D*.5-.04,0.,1.03,.07,3.54,.18,0x9ca3a6);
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
            for(double X:{-6.,6.})
                Plate(X,Side*(W+Body)*.25,H-4.1,2.1,(W-Body)*.5,2.8,Graphite);
            Plate(0.,Side*(W*.5-.76),H-4.1,10.,1.52,2.8,Graphite);
            Plate(0.,Side*(W*.5-.17),H-3.8,10.3,.34,.72,0x36c0ae);
        }
        Plate(-D*.5-.09,0.,H*.71,.2,Body-.37,.12,Iron);
        Plate(-D*.5-.08,-9.6,3.21,.18,6.53,1.34,0xf2f3f2);
        return;
    }
    if(HB){
        Plate(.14,0.,H*.5,D-.28,51.42,H-.36,Graphite);
        Plate(-9.7,0.,H*.5,.36,51.66,H-.72,0xb4bdc6);
        Plate(-9.9,-18.7,2.36,.1,5.91,.54,0xe9ebed);
        Plate(0.,0.,H-.13,D-1.6,49.8,.26,Iron);
        Plate(0.,0.,.13,D-1.6,49.8,.26,Dark);
        for(double S:{-1.,1.})for(int J=-7;J<=7;++J)
            Plate(J*1.16,25.81*S,H*.5,.38,.38,H-1.82,Graphite);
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
            case '8': Path="0228866035"; break;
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

// Local centimetres in the movable equipment frame. Stands and harness
// bends are visual details independent of real service clearances.
void Equipment(const solar::Game& G,bool Preview,const FUpgradeSample* Sample=nullptr)
{
    DeviceBody(G.cfg,&G,Preview,Sample);
    if(!Sample && G.cfg.hasACStore()) ACStoreInstalled(G.cfg,Preview || G.live());
}
void DeviceBody(const solar::Build& B,const solar::Game* G,bool Preview,const FUpgradeSample* Sample,int MountedStation=0)
{
    using namespace solarpaint;
    const int Id=Sample?Sample->Unit:B.stationUnit(MountedStation);
    // A trial shows one cabinet even when the underlying AC source is a pair.
    if(!Sample && !MountedStation && B.dualHMS() && !B.labModel()) DeviceBody(B,G,Preview,nullptr,1);
    const auto Face=B.unitAnchor().face;
    const FQuat Rot=Sample?Sample->Rotation:Tilt(B.inclination(Face));
    const bool InCarton=Sample && Sample->InCarton;
    const bool Mounted=Face==solar::Face::Facade;
    // An AC retrofit leaves the original microinverter and its bracket intact.
    const bool HasPack=Sample?Id>=0 && Id<solar::deviceCount && solar::batteryWh[Id]>0:!B.hasACStore() && B.storage()>0.;
    const bool Map0=solar::mapSeries::has(Id);
    const bool Sun=Id==20 || Id==21 || Map0;
    const bool NEP=Id==solar::bdm600x;
    const bool Hybrid=Sun || (Id>=8 && Id<16), Micro=Id<2 || Id==6 || Id==17 || NEP;
    const bool Solix=Id==2 || Id==4 || solar::Sun500::supports(Id) || Id==solar::Flow2400::id;
    const bool Ready=Preview || (G && (G->cablePending() || G->step>=solar::Step::Link));
    const bool ShowPack=HasPack && (Preview || (G && G->step>=solar::Step::Unit));
    // A replacement may be shown in a carton before the live system
    // switches over. Its socket count belongs to the new enclosure.
    const int Channels=Micro?(Id==0 || NEP?2:4):Solix || Id==16?4:B.strings();
    constexpr int Carbon=0x1e2025, Seal=0x111318, Screen=0x101a22, Silver=0x9ea0a6,
        Steel=0x67696e, SlateGrey=0x55575c, Ice=0x59d5ff, Pearl=0xdedfdc, CableGrey=0x22262b;
    const bool Powered=Sample?Sample->Powered:Preview || (G && G->live());
    const int Light=Powered?Ice:0x426375;
    const double Plinth=Hybrid?3.:Id==6?3.5:Id==7 || Id==16?8.:Id==4 || Id==5 || solar::Sun500::supports(Id)?14.:18.;
    const double FootZ=HasPack?Plinth+(Id==16?0.:1.65):NEP?37.1:Id==0?36.6:34.7;
    const int RailStation=Sample?Sample->Station:MountedStation;
    const bool RemoteRack=B.multiPV() && RailStation>0 && !InCarton;
    const double Lift=(!Sample || RemoteRack) && HasPack && !Hybrid && ShowPack?UpgradeStack(B,RailStation):0.;
    const double Offset=RemoteRack || MountedStation?B.stationOffset(RailStation):0.;
    bool DrawingRail=false;
    double Shift=0.;
    auto At=[&](double X,double Y,double Z){
        if(DrawingRail) return P(B.unitAt(X,Offset+Y,Z+Lift));
        if(Sample) return Sample->Bottom+Rot.RotateVector(FVector(X,Y,Z-FootZ));
        return P(B.unitAt(X,Offset+Y,Z+Shift));
    };
    auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Tone){
        Part(At(X,Y,Z),FVector(D,W,H),Tone,Rot);
    };
    auto Disk=[&](double X,double Y,double Z,double D,double Diam,int Tone){
        Beam(At(X,Y,Z),At(X-D,Y,Z),Diam,Tone,true);
    };
    auto Cap=[&](double X,double Y,double Z,double D,double W,double H,double Radius,int Tone){
        // Extruded round-corner fascia. Slight recesses prevent coplanar lids.
        Block(X,Y,Z,D,W-2.*Radius,H,Tone);
        Block(X,Y,Z,D-.035,W,H-2.*Radius,Tone);
        for(double S:{-1.,1.}) for(double J:{-1.,1.})
            Disk(X+D*.5-.025,Y+S*(W*.5-Radius),Z+J*(H*.5-Radius),D-.05,Radius*2.,Tone);
    };
    auto Case=[&](double X,double Y,double Z,double D,double W,double H,double Radius,int Tone){
        const double A=D*.5-Radius,C=W*.5-Radius,E=H*.5-Radius;
        Block(X,Y,Z,D,2.*C,2.*E,Tone);
        Block(X,Y,Z,2.*A,W,2.*E,Tone);
        Block(X,Y,Z,2.*A,2.*C,H,Tone);
        for(double S:{-1.,1.})for(double J:{-1.,1.}){
            Beam(At(X-A,Y+S*C,Z+J*E),At(X+A,Y+S*C,Z+J*E),2.*Radius,Tone,true);
            Beam(At(X+S*A,Y-C,Z+J*E),At(X+S*A,Y+C,Z+J*E),2.*Radius,Tone,true);
            Beam(At(X+S*A,Y+J*C,Z-E),At(X+S*A,Y+J*C,Z+E),2.*Radius,Tone,true);
            for(double K:{-1.,1.})Ellipsoid(At(X+S*A,Y+J*C,Z+K*E),FVector(2.*Radius),Tone);
        }
    };
    auto Cord=[&](FVector Start,FVector C1,FVector C2,FVector End,double Size,int Count=8){
        FVector Prev=Start;
        for(int K=1;K<=Count;K++){
            const double U=double(K)/Count,V=1.-U;
            const auto Point=Start*(V*V*V)+C1*(3.*V*V*U)+C2*(3.*V*U*U)+End*(U*U*U);
            const auto Overhang=(Point-Prev).GetSafeNormal()*(Size*.085);
            Beam(Prev-Overhang,Point+Overhang,Size,CableGrey,true);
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
            Block(SplitLeg?9.5:.5,Post,2.1,SplitLeg?24.:42.,4.7,1.48,Iron);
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
            Block(-19.42,28.2,Plinth-.61,.5,32.,1.4,Iron);
        }else{
            Block(-.5,0.,Plinth-.42,38.,Span*2.,.84,Zinc);
            Block(-19.42,0.,Plinth-.61,.5,Span*2.,1.4,Iron);
        }
    }
    if(Lift>0.){
        for(int I=0;I<B.packs;++I)
            UpgradeModule(At(UpgradePackX(Id,B.pack),0.,FootZ+I*UpgradePitch(B.pack)),Rot,B.pack,Ready);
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
    if(const auto* TrialModel=B.labModel();TrialModel && !Sample)
    {
        // The stand and cable routes stay with the home. Only the test
        // enclosure changes, using the physical dimensions of the variant.
        const double TW=TrialModel->width, TH=TrialModel->height, TD=TrialModel->depth;
        const auto IsTrial=[&](const char* Key){ return FCStringAnsi::Strcmp(TrialModel->key,Key)==0; };
        auto SideTrialPorts=[&](bool SingleColumn){
            // Front view: DC on the rear edge of the left cheek. A Jackery
            // has a single vertical line of contacts, the others two.
            const double Half=TW*.5,Back=TD*.5;
            for(int J=0;J<TrialModel->inputs;++J){
                const double Z=Plinth+TH-4.8-J*(SingleColumn?5.4:3.72);
                for(double Pole:{-1.,1.}){
                    const double X=Back-3.49+(SingleColumn?0.:1.19*Pole);
                    const double H=Z+(SingleColumn?1.26*Pole:0.);
                    Beam(At(X,-Half+.48,H),At(X,-Half-1.42,H),1.85,Seal,true);
                    Beam(At(X,-Half-1.42,H),At(X,-Half-1.71,H),1.52,Pole>0.?0xab4231:Steel,true);
                    if(J>=B.count) continue;
                    const double Lane=-Half-4.-J*1.35+Pole*.36;
                    const auto Corner=At(Back+2.,Lane,Z+Pole*.49);
                    Cord(At(X,-Half-1.71,H),At(X,Lane,H),At(Back,Lane,Z+Pole*.49),Corner,.54);
                    Cord(Corner,At(Back+4.,Lane,Z+9.),At(14.,Socket(J)+Pole,57.),
                         At(2.,Socket(J)+Pole*.46,63.4),.54);
                }
            }
            for(int J=0;J<2;++J){
                const double H=Plinth+TH-5.3-J*7.;
                Beam(At(Back-4.6,Half-.38,H),At(Back-4.6,Half+1.43,H),4.6,Seal,true);
                if(J)Block(Back-4.6,Half+1.52,H,5.2,.43,5.21,SlateGrey);
            }
        };
        auto PressedSheet=[&](double X,double Y,double Z,double Width,double Height,double Slope,int Tone){
            Part(At(X,Y,Z),{.23,Width,Height*std::hypot(1.,Slope)},Tone,
                Rot*FQuat(FVector::RightVector,FMath::Atan(Slope)));
        };
        #include "SolarLabCabinets.inl"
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
            Block(-4.4,-Half+1.26,Plinth+9.65,7.23,.54,15.2,0x474e63);
            Block(3.38,-Half+.98,Plinth+8.8,7.42,.96,14.8,0x545e76);
            Beam(At(3.4,-Half+.84,Plinth+17.7),At(3.4,-Half+.04,Plinth+17.7),1.25,0x79f0c3,true);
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
                const double Zc=Plinth+4.1+J*3.48;
                const auto Guide=At(-4.5,-Half-3.6,Zc+.78);
                for(int K=0;K<2;++K)
                {
                    const double Xc=-5.7+K*2.42,Zp=Zc+K*1.51;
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
                for(int J=0;J<2;++J)
                    Block(Rear-3.24,Half-.2,Plinth+13.5+J*10.,3.2,2.3,5.9,Seal);
            }
            else
            {
                // One CBE main unit, without the optional stack modules.
                Case(0.,0.,Plinth+TH*.5+.35,TD,TW,TH-.7,1.13,0x6a6d75);
                Cap(FX-.1,0.,TopZ-5.2,.43,TW-.38,9.86,.57,0x090b0f);
                Block(FX-.18,0.,TopZ-10.43,.35,TW-.65,.53,0xdfebf5);
                Mark("SOC",FX-.39,0.,TopZ-5.2,1.63,0.,0xe9f1fb);
                for(int J=0;J<4;++J) Block(FX-.37,-8.,TopZ-6.2+J*.64,.22,1.36,.34,Ice);
                Mark("CONOW",FX-.16,0.,Plinth+5.4,1.65,0.,Seal);
                for(double D:{-1.,1.})
                {
                    Block(-.3,D*Half,TopZ-5.4,21.,.19,7.8,Seal);
                    for(int J=-9;J<=9;++J)
                        Block(J*1.14,D*(Half+.09),Plinth+12.8,.43,.32,20.5,SlateGrey);
                }
            }
            if(!Tower){ SideTrialPorts(false); return; }
            for(int J=0;J<TrialModel->inputs;++J)
            {
                const double Y=(J-1.5)*7.;
                const auto Port=Tower?At(Rear-3.24,Half+.88,Plinth+12.5+(J/2)*10.+(J%2)*2.):At(Rear,Y,TopZ-5.6);
                const auto Guide=Tower?At(Rear+3.,Half+2.,Plinth+11.+J*5.):At(Rear+2.,Y,TopZ-5.6);
                Beam(Port,Guide,1.22,Carbon,true);
                if(J<B.count) Cord(Guide,Guide+Rot.RotateVector({4.,0.,0.}),At(19.,Socket(J),60.),At(2.,Socket(J),63.4),.84);
            }
        }
        else if(IsTrial("hp2000ultra") || IsTrial("avocadoorbitm"))
        {
            const bool Orange=IsTrial("hp2000ultra");
            const int Trim=Orange?0xf37926:0x9bc96b;
            const double BodyZ=Plinth+TH*.5,FrontX=-TD*.5;
            Case(0.,0.,BodyZ,TD,TW,TH,1.5,Orange?0xe1e4e6:0xadafb2);
            const double Band=Plinth+(Orange?20.5:12.9);
            Block(FrontX-.14,0.,Band,.29,TW-2.,Orange?1.1:1.55,Orange?Steel:Seal);
            const double ReadoutZ=Plinth+(Orange?9.1:18.);
            Cap(FrontX-.17,0.,ReadoutZ,.37,Orange?13.4:31.8,2.4,.95,Screen);
            for(int J=0;J<5;++J) Block(FrontX-.39,J*1.2-2.4,ReadoutZ,.12,.87,.43,Light);
            Mark(Orange?"JACKERY":"AVOCADO",FrontX-.13,0.,Plinth+(Orange?14.9:7.8),1.72,0.,Orange?Trim:Carbon);
            Mark(Orange?"2000 ULTRA":"ORBIT M",FrontX-.14,0.,Plinth+(Orange?12.58:5.48),.87,0.,Steel);
            if(!Orange) for(int J=-21;J<=21;++J)
                Block(0.,J*.88,Plinth+TH-.12,TD-2.,.34,1.3,Silver);
            for(double Sign:{-1.,1.})
            {
                Block(0.,Sign*TW*.5,Band-2.,TD*.52,.7,1.9,Seal);
                if(Orange) Block(0.,Sign*(TW*.5+.2),Band-.6,TD*.52,.51,.75,Trim);
                for(int J=0;J<9;++J) Block(J*1.4-5.6,Sign*(TW*.5+.07),BodyZ-2.,.57,.21,7.,Carbon);
                for(double Xs:{-1.,1.}) Block(Xs*(TD*.5-3.),Sign*(TW*.5-3.),Plinth+.34,4.,4.,.68,Rubber);
            }
            SideTrialPorts(Orange);
        }
        else
        {
            // Microinverter styling is keyed by model, independent of the
            // positions and number of battery rows in the trial catalogue.
            const bool Deye=IsTrial("sunm80g4"), Neo=IsTrial("neo800mx"), EZ=IsTrial("ez1m");
            if(!Deye && !Neo && !EZ && !IsTrial("evt800b"))return;
            #include "SolarTrialMicro.inl"
            if(EZ){
                for(int J=0;J<4;++J){
                    const double Y=(J-1.5)*3.25;
                    Beam(At(13.,Y,35.22),At(13.,Y,31.72),1.53,Seal,true);
                    Beam(At(13.,Y,32.66),At(13.,Y,32.25),1.77,J%2?Steel:Iron,true);
                }
                Beam(At(13.,-TW*.5,48.45),At(13.,-TW*.5-3.68,48.45),1.71,Seal,true);
                return;
            }
            for(double Sign:{-1.,1.})
            {
                const double Side=Sign*TW*.5;
                for(double Z:{40.9,45.1})
                {
                    Beam(At(13.,Side,Z),At(13.,Side+Sign*2.7,Z),1.5,Seal,true);
                    Beam(At(13.,Side+Sign*2.2,Z),At(13.,Side+Sign*3.1,Z),1.19,Zinc,true);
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
        const double LidZ=10.5+36.*Modules;
        const double Bank=InCarton?67.:B.stationOffset(1);
        const double S=Bank>0.?1.:-1.;
        constexpr int Shell=0xe7e6e2, Trim=0xacada8, Ink=0x32353a;
        if(ShowPack && Modules>0){
            if(!InCarton){
                for(double J:{-24.,24.}){
                    Block(-1.5,Bank+J,1.42,27.,4.,2.84,Rubber);
                    if(Mounted){
                        Block(22.,Bank+J,(LidZ+4.5)*.5,4.,4.,LidZ+3.5,Iron);
                        for(double Z:{2.,LidZ*.5,LidZ-4.5})Block(11.,Bank+J,Z,22.,2.6,2.4,Zinc);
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
                    Block(1.7,Bank+Edge*29.48,Z,12.4,.31,22.2,Trim);
                    for(int N=0;N<6;++N)
                        Block(2.,Bank+Edge*29.68,Z+N*2.35-5.88,10.6,.15,.47,Steel);
                }
            }
            Case(-1.5,Bank,LidZ,25.5,59.,14.98,1.47,Shell);
            Cap(-14.23,Bank,LidZ-.76,.48,18.3,6.41,3.05,Trim);
            Cap(-14.51,Bank,LidZ-.76,.23,17.92,6.10,2.98,Pearl);
            Mark("HUAWEI",-14.72,Bank,LidZ-.38,.88,0.,Steel);
            Block(-14.73,Bank,LidZ-2.1,.2,3.25,.32,Ready?Light:Steel);
            if(Ready && !InCarton){
                // Covered link between the two independent floor stands.
                const double Width=std::abs(Bank)-29.5;
                Block(15.,S*Width*.5,4.64,4.2,Width,3.54,Iron);
                Block(15.,S*Width*.5,6.52,4.48,Width,.32,Trim);
                Block(14.,Bank-S*28.,LidZ*.5+1.75,3.55,3.19,LidZ-5.5,Iron);
                Cord(At(14.,Bank-S*28.,LidZ-1.5),At(13.,Bank-S*31.,LidZ+3.5),
                    At(7.,Bank-S*32.,LidZ+.5),At(3.,Bank-S*29.,LidZ-.5),1.8);
                Cord(At(15.,0.,6.),At(15.,0.,15.),At(1.,0.,3.),At(-1.,0.,10.),1.65);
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
            Block(X-.13,0.,33.-H*.5+.28,.12,3.04,.27,Light);
        };
        if(Map0){
            // SUN2000-5/6/8/10/12K-MAP0. Bracket to face 130 mm.
            // The two DC pairs leave underneath and rise behind the case.
            Case(-.54,0.,33.,8.81,47.7,44.8,2.9,0x93989b);
            Cap(-5.41,0.,33.,5.18,49.,46.,3.31,0xe9ebed);
            Cap(-8.04,0.,33.,.16,47.1,44.1,3.42,0xf2f2f2);
            SunWindow(-8.16,14.5,5.7);
            for(int N=-15;N<=15;N++)Block(3.83,1.28*N,32.65,2.31,.32,38.5,Steel);
            for(double K:{-1.,1.}){
                Block(4.41,14.3*K,33.,1.18,3.12,43.,Alloy);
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
            for(int J=0;J<3;++J)for(double Pole:{-1.,1.}){
                const double X=-2.83-1.91*Pole,Y=-15.71+3.1*J;
                Beam(At(X,Y,9.88),At(X,Y,8.4),2.13,J==2?Steel:Ink,true);
                Beam(At(X,Y,8.4),At(X,Y,6.85),1.61,Seal,true);
                Beam(At(X,Y,6.85),At(X,Y,6.5),1.43,Pole>0.?0x923625:Steel,true);
                if(J==2 || J>=Channels || InCarton)continue;
                // Front row passes under the rear row before entering its
                // own lane. The two measured player sockets stay unchanged.
                const double Lane=Y+Pole*.63,Low=Pole>0.?3.7:5.1;
                const auto Turn=At(7.8,Lane,Low),Bend=At(9.5,Lane,12.);
                Cord(At(X,Y,6.5),At(X,Y,Low),At(X+2.,Lane,Low),Turn,.54);
                Cord(Turn,At(9.5,Lane,Low),At(9.5,Lane,9.),Bend,.54);
                Cord(Bend,At(9.5,Lane,39.),At(9.5,Socket(J)+Pole,60.),At(1.,Socket(J)+Pole*.45,62.6),.54);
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
        Case(1.9,0.,33.,16.,53.9,45.64,2.75,Ink);
        for(double Edge:{-1.,1.}){
            for(int J=0;J<19;++J)Block(5.3,Edge*26.99,15.+J*1.96,9.42,.55,.49,0x44484a);
            if(!InCarton)Block(12.4,Edge*17.,36.,7.14,3.7,4.2,Zinc);
        }
        Cap(-9.45,0.,33.,6.9,54.6,46.,3.47,Shell);
        Cap(-12.9,0.,33.,.47,52.6,44.1,2.95,0xf1f0eb);
        SunWindow(-13.19,14.9,6.1);
        Mark("15K",-13.26,19.1,14.1,.84,0.,Steel);
        // SUN2000-15K-MB0 manual, fig. 2-11. The two MPPTs share
        // four PV pairs. BAT1 and BAT2 have separate sockets beside PV4.
        // Route only the active PV leads back to the existing game rail.
        for(int J=0;J<6;++J)for(double Pole:{-1.,1.}){
            const bool BatteryPort=J>=4;
            const double X=-3.74-1.92*Pole,Y=-13.6+3.45*J;
            Beam(At(X,Y,10.45),At(X,Y,8.85),2.32,BatteryPort?Steel:Ink,true);
            Beam(At(X,Y,8.85),At(X,Y,7.15),1.81,Seal,true);
            Beam(At(X,Y,7.15),At(X,Y,6.7),1.51,Pole>0.?0x923625:Steel,true);
            if(!BatteryPort && J<Channels && !InCarton){
                const double Zlow=Pole>0.?3.78:5.21;
                const auto Turn=At(10.3,Y+Pole*.62,Zlow);
                const auto Bend=At(12.1,Y+Pole*.62,10.);
                Cord(At(X,Y,6.7),At(X,Y,Zlow),At(X+2.,Y+Pole*.62,Zlow),Turn,.54);
                Cord(Turn,At(12.1,Y+Pole*.62,Zlow),At(12.1,Y+Pole*.62,8.),Bend,.54);
                Cord(Bend,At(12.1,Y+Pole*.62,39.),At(12.1,Socket(J)+Pole,60.),
                    At(1.,Socket(J)+Pole*.45,62.6),.54);
            }
        }
        // The fan is behind the DC bank, not a seventh terminal.
        Block(-3.78,0.,10.55,7.88,45.21,.75,Ink);
        BottomFan(4.79,0.,10.25,7.85);
        for(int N=0;N<6;++N)for(double Sign:{-1.,1.})
            Block(4.79,Sign*(5.2+N*1.1),10.02,6.95,.42,.49,Rim);
        // Underside ventilation valve, COM and the keyed AC housing.
        for(double Y:{-20.4,13.4}){
            Beam(At(.6,Y,10.45),At(.6,Y,8.95),4.15,Ink,true);
            Beam(At(.6,Y,8.95),At(.6,Y,7.4),3.49,Seal,true);
        }
        Block(.6,20.2,9.34,7.4,6.7,2.14,Ink);
        Block(.6,20.2,7.95,6.45,5.83,.71,Seal);
        Beam(At(.6,20.2,7.68),At(.6,20.2,5.47),4.22,Iron,true);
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
            Beam(At(-2.+J*8.2,S*Foot,Plinth),At(-2.+J*8.2,S*Foot,Base+.32),3.2,Carbon,true);
        }
        Shift=Lift;
    }
    #include "SolarSideStorage.inl"
    auto StreamRear=[&](double Rear,double Spacing,double Lower,double Upper){
        Beam(At(Rear-.37,10.,Upper),At(Rear+.64,10.,Upper),4.15,Carbon,true);
        Beam(At(Rear+.64,10.,Upper),At(Rear+.88,10.,Upper),2.87,Seal,true);
        if(Id==7){
            // Ultra: two covered AC outlets and the separate parallel port.
            Block(Rear-.04,-1.7,Upper,.49,18.6,6.38,Carbon);
            for(double Y:{-6.,2.55}){
                Beam(At(Rear+.09,Y,Upper),At(Rear+.64,Y,Upper),5.24,Seal,true);
                Block(Rear+.53,Y,Upper+2.5,.51,3.8,.59,Steel);
            }
            Beam(At(Rear-.11,-10.65,Upper-5.5),At(Rear+.86,-10.65,Upper-5.5),3.51,Seal,true);
        }else{
            Block(Rear-.06,0.,Lower,.36,26.8,4.2,Carbon);
            Beam(At(3.,14.19,Upper-6.),At(3.,15.14,Upper-6.),5.12,Seal,true);
            Block(3.,15.21,Upper-6.,5.34,.32,5.45,Graphite);
        }
        for(int J=0;J<Channels;++J){
            const double Y=(J-1.5)*Spacing;
            const bool Used=Ready && UsedInput(J);
            const auto Join=At(Rear+3.63,Y,Lower+3.45);
            for(double S:{-1.,1.}){
                Beam(At(Rear-.25,Y+S*1.1,Lower),At(Rear+.83,Y+S*1.1,Lower),1.81,Seal,true);
                Beam(At(Rear+.83,Y+S*1.1,Lower),At(Rear+.97,Y+S*1.1,Lower),1.45,S>0.?0x9b4436:Steel,true);
                if(Used){
                    const auto End=At(Rear+2.52,Y+S*1.1,Lower);
                    Beam(At(Rear+.96,Y+S*1.1,Lower),End,1.4,Carbon,true);
                    Cord(End,At(Rear+3.6,Y+S*1.1,Lower),At(Rear+3.63,Y+S*.58,Lower+1.7),
                        Join+Rot.RotateVector({0.,S*.22,0.}),.57,3);
                }else Beam(At(Rear+.95,Y+S*1.1,Lower),At(Rear+1.29,Y+S*1.1,Lower),1.21,Seal,true);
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
        StreamRear(12.9,6.37,Base+12.42,Base+45.13);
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
        const int UpperTone=Four?0x0d1118:0x8c8d92,LowerTone=Four?0x797b80:0x494b50;
        Block((EdgeX+Rear)*.5,0.,Base+H*.5,Rear-EdgeX,45.3,H,Steel);
        // Low-profile rear sink, finger wells under the top rails and rubber
        // end stops. The scallop stays dark when viewed from above.
        for(int J=-10;J<=10;J++)Block(Rear-.21,J*1.94,Base+H*.5,1.1,.51,H-.59,Carbon);
        Block((EdgeX+Rear)*.5,0.,Top+.035,Rear-EdgeX-.1,36.98,.08,Carbon);
        Block((EdgeX+Rear)*.5,0.,Top+.10,Rear-EdgeX-.67,36.31,.11,Four?0x606268:Steel);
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
        constexpr double StripWidth=6.5/Returns;
        for(double S:{-1.,1.}){
            for(int J=0;J<Returns;J++){
                const double U=(J+.5)/Returns,Y=S*(Inner+6.5*U);
                const double A=Left-Lower*U, End=Right+Upper*U;
                Plane(Base,A,Y,StripWidth+.006,LowerTone,false);
                Plane(End,Top,Y,StripWidth+.006,UpperTone,true);
                Part(At(Front+1.52*U,Y,(A+End)*.5),{.29,StripWidth*1.035,End-A+.061},Four?SlateGrey:Steel,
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
            if(Four){
                const auto Faceplate=Rot*FQuat(FVector::RightVector,FMath::Atan(1.52/Upper));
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

        for(double Z:{Base+H*(Four?.478:.385),Base+H*(Four?.847:.692)}){
            Beam(At(Rear-3.4,22.,Z),At(Rear-3.4,23.5,Z),4.79,Carbon,true);
            Beam(At(Rear-3.4,23.5,Z),At(Rear-3.4,23.9,Z),3.89,Seal,true);
            Block(Rear-3.4,23.66,Z+2.17,3.98,.83,.66,Carbon);
            Block(Rear-3.4,23.87,Z-1.76,1.31,.37,.44,Steel);
        }
        return;
    }
    if(ShowPack && Id==3){
        // SolarFlow 800 Pro 2: satin two-piece shell with contrasting clips.
        const double JointZ=Base+17.31;
        Case(-1.,0.,Base+8.65,23.63,39.27,17.3,1.04,Silver);
        Block(-12.82,0.,Base+11.8,.12,37.,.19,Steel);
        Mark("SOLARFLOW",-12.92,0.,Base+3.09,.77,0.,White);
        for(double S:{-1.,1.}){
            Block(-1.,S*19.85,JointZ-1.11,14.,1.6,2.4,Carbon);
            Block(-1.,S*20.78,JointZ-1.11,13.,.37,2.,0x209d91);
        }
        if(!Ready)return;
        Case(-1.,0.,JointZ+4.25,23.63,39.27,8.48,1.,0xb7b9be);
        Case(-1.,0.,JointZ+8.5,23.7,39.6,1.11,.53,Silver);
        Block(-1.,0.,JointZ+.14,23.8,39.7,.64,Steel);
        Cap(-12.91,0.,JointZ+4.2,.48,10.5,2.98,1.46,Screen);
        for(int J=0;J<5;J++)Block(-13.19,-1.7+.85*J,JointZ+4.2,.08,.51,.81,Light);
        Mark("ZENDURE",-12.94,-12.,JointZ+4.2,.84,0.,Steel);
        Disk(-12.75,13.3,JointZ+4.2,.53,2.,Iron);
        Disk(-13.27,13.3,JointZ+4.2,.1,1.56,Alloy);
        // SolarFlow 800 Pro 2 section 6.2: two 2x2 PV banks flank the
        // antenna and auxiliary DC port. Each pair feeds one rail jacket.
        const double Row=JointZ+4.25;
        for(double S:{-1.,1.})Block(-1.+S*6.57,19.63,Row,5.85,.32,5.02,Seal);
        for(int J=0;J<4;++J){
            const double X=J==0?6.88:J==1?4.26:J==2?-6.26:-8.88;
            Beam(At(X,19.76,Row-1.15),At(X,21.21,Row-1.15),1.81,Carbon,true);
            Beam(At(X,21.19,Row-1.15),At(X,21.52,Row-1.15),1.48,Seal,true);
            if(J<Channels){
                Lead(J,X,19.77,Row+1.15,7.3+J);
                if(!InCarton)Cord(At(X,21.52,Row-1.15),At(X,22.95,Row-1.15),
                    At(X,22.67,Row+.25),At(X,22.67,Row+1.15),.53,5);
            }else Beam(At(X,19.76,Row+1.15),At(X,21.52,Row+1.15),1.81,Carbon,true);
        }
        Beam(At(-2.2,19.49,Row),At(-2.2,20.96,Row),1.87,Seal,true);
        Beam(At(-2.2,20.96,Row),At(-2.2,22.78,Row),1.06,Carbon,true);
        Beam(At(.41,19.49,Row),At(.41,20.47,Row),1.77,Steel,true);
        Beam(At(.41,20.47,Row),At(.41,20.71,Row),1.2,Seal,true);
        Block(-5.71,-19.67,Row,6.52,.46,6.45,Steel);
        Beam(At(-5.71,-19.86,Row),At(-5.71,-21.1,Row),5.58,Silver,true);
        Block(-5.71,-20.4,Row+2.86,4.27,1.31,.59,Carbon);
        Beam(At(3.82,-19.4,Row),At(3.82,-21.1,Row),3.49,Carbon,true);
        Beam(At(3.82,-21.1,Row),At(3.82,-21.37,Row),2.71,Seal,true);
        return;
    }
    if(ShowPack && Id==7){
        // STREAM Ultra has a narrow, upright inset front with a wrapping
        // charcoal frame, recessed handholds and a vertical control strip.
        const double CenterZ=Base+22.03;
        Case(-1.6,0.,CenterZ,26.8,25.5,44.1,2.66,Carbon);
        Cap(-14.78,-.52,CenterZ,1.45,23.16,41.45,2.56,Seal);
        Cap(-15.53,-.52,CenterZ,.71,22.17,40.86,2.27,Silver);
        for(double S:{-1.,1.}){
            Block(-1.,S*12.72,CenterZ+13.9,14.,.36,5.02,Seal);
            Block(-1.,S*12.9,CenterZ+11.42,13.7,.21,.53,Steel);
            Block(-15.41,S*11.01-.52,CenterZ,.42,.24,35.8,Steel);
        }
        if(!Ready)return;
        Block(-14.55,11.52,CenterZ,.59,1.11,32.4,Seal);
        Block(-14.96,11.52,CenterZ+9.21,.43,.69,3.8,0xc3a573);
        Block(-14.93,11.52,CenterZ+14.2,.35,.32,4.2,Light);
        auto VerticalLogo=[&](double X,double Y,double Z){
            return At(X,-9.6+Z,CenterZ+13.-Y);
        };
        DeviceLettering(VerticalLogo,"ECOFLOW",-15.96,0.,0.,1.43,0.,Rim);
        for(int J=0;J<12;J++)Block(-2.51+.61*J,0.,CenterZ+22.07,.31,21.5,.18,Seal);
        StreamRear(11.62,5.5,Base+10.,Base+38.);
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
        for(double S:{-1.,1.}){
            Block(-2.,S*25.96,CenterZ+11.,12.,.35,3.2,Seal);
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
        Block(-7.32,26.25,CenterZ+11.,4.21,.39,3.98,Graphite);
        for(int J=0;J<3;++J){
            const double X=-2.83+3.46*J;
            Beam(At(X,25.9,CenterZ+11.),At(X,26.81,CenterZ+11.),J==1?2.16:2.86,Seal,true);
            Beam(At(X,26.81,CenterZ+11.),At(X,26.91,CenterZ+11.),1.56,Steel,true);
        }
        Beam(At(-2.,25.86,CenterZ+5.33),At(-2.,26.84,CenterZ+5.33),3.39,Seal,true);
        Beam(At(-2.,26.84,CenterZ+5.33),At(-2.,26.98,CenterZ+5.33),2.68,Steel,true);
        if(Id==5){
            // X only: four vertically paired contacts on the left.
            for(int J=0;J<4;++J){
                const double X=-7.4+3.59*J;
                for(double Pole:{-1.,1.}){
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
        Cap(-2.825,0.,43.7,4.65,22.7,13.2,.72,0xb6bcbf);
        // EU 600X front: two aluminium fields with a narrow darker
        // division, a small inspection lens at left and the red wordmark.
        Cap(FaceX+.04,4.47,43.7,.26,13.27,12.92,.48,0xd8dbdb);
        Cap(FaceX+.04,-7.2,43.7,.26,7.89,12.92,.48,0xc0c5c6);
        Block(FaceX-.04,-2.72,43.7,.24,1.08,13.18,0x878d91);
        for(double K:{-1.,1.})Block(FaceX-.15,-2.72+K*.46,43.7,.1,.11,13.,0xadb3b5);
        for(double S:{-1.,1.})
        {
            if(!Sample)Block(8.02,S*7.31,44.,17.08,1.56,2.1,Iron);
            Block(-.81,S*7.31,51.25,.48,1.68,3.77,Carbon);
            Block(-.81,S*4.97,51.23,.48,1.22,3.8,Carbon);
            Block(-.81,S*6.09,53.01,.48,2.54,.63,Carbon);
            for(double T:{-1.,1.})Pin(FaceX-.12,S*10.83,43.7+T*5.98,.49);
        }
        Block(-.81,0.,52.83,.48,10.33,1.,Carbon);
        Mark("NEP",FaceX-.23,4.37,43.7,2.96,0.,0xac2726);
        Disk(FaceX-.07,-8.29,43.7,.12,1.14,Seal);
        Disk(FaceX-.18,-8.29,43.7,.1,.69,Light);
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
    // HMS-800-2WB, HMS-1600-4WB and HMS-2000-4WB. The bridge above is an
    // actual opening with slotted ears, visible from both sides of the rack.
    const bool Quad=Id!=0;
    // HiFlow Pro 4WB and 2WB. The lid, ribs and folded bracket are
    // included in the rated case envelope, the cable tails are separate.
    const double Width=Quad?33.1:26.1, Depth=Quad?3.18:2.49;
    // Both 4WB variants share a 218 mm case. Raise only the bracket on
    // the AC bundle to clear the storage lid. HMSTail stays on its datum.
    const double Height=Quad?21.8:18.;
    const double Z0=Id==6?53.6:43.7, Top=Z0+Height*.5, Side=Width*.5;
    const double Front=-3.-Depth*.5, Back=-3.+Depth*.5;
    Cap(-3.,0.,Z0,Depth,Width,Height,.98,Carbon);
    for(double S:{-1.,1.}){
        if(!Sample)Block((16.59+Back)*.5,S*8.15,Z0,16.61-Back,1.71,2.72,Iron);
        Block(Back,S*6.28,Top+1.6,.57,1.79,4.,Rim);
        Block(Back,S*10.19,Top+1.31,.57,1.79,3.02,Rim);
        Block(Back,S*8.17,Top+.52,.57,4.3,1.24,Rim);
        Block(Back,S*10.34,Top+3.22,.57,1.47,.83,Rim);
        Block(Back,S*7.54,Top+3.22,.57,1.45,.83,Rim);
        Block(Back-.13,S*10.34,Top+3.65,.78,1.47,.29,Iron);
        Pin(Back-.31,S*8.15,Top+.47,.75);
    }
    Block(Back,0.,Top+3.17,.57,13.62,1.04,Rim);
    Block(Back-.09,0.,Top+3.65,.76,16.54,.29,Iron);
    Pin(Back-.29,0.,Top+3.17,.7);
    if(Quad){
        Cap(Back+.06,0.,Z0,.24,Width-.16,Height-.13,.92,Silver);
        const int Fins=21;
        for(int J=0;J<Fins;J++)
            Block(Front-.14,0.,Z0+(Height-1.43)*(J/(Fins-1.)-.5),.44,
                  Width-((J==0||J==Fins-1)?2.44:.74),.38,0x2d3034);
        for(int J=-9;J<=9;J++)
            Block(-3.+.14,J*1.62,Top-.34,Depth-.38,.46,1.18,0x2d3034);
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
        const double LabelZ=Z0+Height*.217;
        Block(Front-.32,-3.15,LabelZ,.21,12.37,2.58,Rim);
        Block(Front-.431,-3.15,LabelZ,.044,12.1,2.28,Carbon);
        Mark(Id==17?"HMS 2000":"HMS 1600",Front-.513,-2.62,LabelZ,1.28,0.,Pearl);
        Disk(Front-.44,-8.17,LabelZ,.11,.73,Seal);
        Disk(Front-.54,-8.17,LabelZ,.07,.45,Light);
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
        Disk(Front-.39,10.15,Z0+4.42,.09,.83,Seal);
        Disk(Front-.47,10.15,Z0+4.42,.065,.51,Light);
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
        Block(Back+.23,-5.7,Z0+1.66,.15,6.42,2.3,Iron);
        Block(Back+.30,-5.7,Z0+1.66,.063,5.86,1.84,Carbon);
        for(int J=0;J<3;J++)Block(Back+.335,-5.7,Z0+1.18+J*.46,.06,4.7-J*.79,.12,0xc4c8ca);
        Disk(Back+.4,-7.55,Z0-5.15,.22,.85,Seal);
        Disk(Back+.415,-7.55,Z0-5.15,.046,.46,Light);
        for(int J=-8;J<=8;++J)
            Block(-3.+.08,J*1.39,Top-.22,Depth-.38,.37,.96,0x2d3034);
        Beam(At(Back+.22,Side-.26,Z0+2.7),At(Back+.22,Side+1.55,Z0+2.7),.76,Carbon,true);
        for(double S:{-1.,1.}){
            for(int J=-1;J<=1;J++)Pin(Front-.31,J*8.7,Z0+S*(Height*.5-.54),.63);
            for(int J=-1;J<=1;J++)Pin(Front-.31,S*(Side-.55),Z0+J*(Height-2.02)*.45,.63);
        }
    }
    // Each input ends on a pair of case leads. Unused inputs and samples
    // show the free housings. Only Harness / WorkHands adds a mating pair.
    for(int J=0;J<Channels;++J){
        const solar::routing::HMSTail Jack{Id,J,0.};
        const double S=Jack.sign();
        const auto Out=Rot.RotateVector(FVector::RightVector)*S;
        for(int K:{-1,1}){
            const double Z=(Id==6?51.6:Z0)-(Quad?4.:2.)+(Quad?(J%2)*3.58:0.)+K*.78;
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
    const double ACZ=Id==6?57.216:Z0+Height*.335;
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
    // Turn the AC lead behind the case before it drops. This keeps the
    // right-hand PV pair clear over its entire insertion stroke.
    const auto ACBack=At(12.,Side+10.,ACZ-3.);
    Cord(At(-3.,Side+12.21,ACZ),At(-3.,Side+18.,ACZ),At(12.,Side+15.,ACZ),ACBack,1.07);
    Cord(ACBack,At(12.,Side+5.,ACZ-6.),At(14.,16.,Id==6?32.:16.),At(14.,16.,Id==6?21.:4.),1.07);
    if(Id==6)Beam(At(14.,16.,21.),At(7.,16.,21.),2.73,Carbon,true);
    else Block(14.,16.,4.18,6.7,3.34,3.21,Carbon);
}

#include "SolarBranch.inl"
#include "SolarBranchWiring.inl"
#include "SolarMicro.inl"
#include "SolarSolixWiring.inl"
