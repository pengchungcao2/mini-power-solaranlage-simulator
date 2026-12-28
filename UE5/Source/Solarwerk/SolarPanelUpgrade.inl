// The purchased batch remains in the transient freight set until the model's
// final test commits it. The original installation is visible throughout.
// This staging and the portable test fixture are for the game only.
static double PanelSkidWidth(const solar::Build& B){return B.flex()?111.:120.;}
static double PanelSkidLevel(const solar::Build& B,int Sheet){return B.flex()?15.3+Sheet*2.7:17.+Sheet*5.2;}
static constexpr double ModuleBay=-42.;

// Second bay of the wide module pallet. Ship the incremental hardware,
// including only the rail splices, hooks and clamps the row actually adds.
void PanelKitTray(const solar::Build& B,const solar::UpgradeOffer& O,FVector Origin,FQuat Q,double Opening)
{
    using namespace solarpaint;
    constexpr int Paper=0xb88b57,Tie=0x187660;
    const double L=solartruck::PackLength(B)-8.;
    auto At=[&](double X,double Y,double Z){return Origin+Q.RotateVector({60.+X,Y,Z+13.});};
    auto Pack=[&](double X,double Y,double Z,FVector Size,int Ink){Part(At(X,Y,Z),Size,Ink,Q);};
    Pack(0.,0.,.6,{78.,L,1.2},Paper);
    Pack(0.,0.,1.7,{76.,L-2.,1.},White);
    for(double S:{-1.,1.}){
        Pack(S*38.4,0.,3.8,{1.2,L,6.6},Paper);
        Pack(0.,S*(L*.5-.6),3.8,{76.,1.2,6.6},Paper);
    }
    const double Bound=1.-UpgradeEase(Opening,.13,.47);
    const bool Tile=O.site==solar::Site::Tile,Ballast=O.site==solar::Site::Flat || O.site==solar::Site::Garden;
    if(O.site==solar::Site::Fence){
        // Reusable mounting bands with a ratchet and a stainless buckle.
        const int Rows=std::min((O.straps+7)/8,int((L-4.)/15.));
        for(int I=0;I<O.straps;++I){
            const double X=(I%8-3.5)*9.,Y=((I/8)%Rows-.5*(Rows-1))*15.,Z=(I/(8*Rows))*4.7;
            Pack(X,Y,Z+3.8,{6.6,12.1,3.2},Rubber);
            Pack(X,Y,Z+5.6,{3.4,11.3,.7},Iron);
            Pack(X,Y+3.6,Z+6.3,{5.9,3.4,1.1},Alloy);
        }
        return;
    }
    // Ballast travels beside the folded feet. Strapping goes over the
    // protective pads, never over the glass.
    const int Rows=std::min(O.kits*2,6);
    for(int I=0;I<O.stones;++I){
        const double X=1.8+(I%2)*24.,Y=((I/2)%Rows-(Rows-1)*.5)*28.;
        const double Z=5.9+(I/(2*Rows))*7.5;
        Pack(X,Y,Z,{23.,27.5,7.4},I%2?0x777571:0x89857e);
        Pack(X,Y,Z+3.8,{22.3,26.8,.22},0x706f6b);
    }
    const int Rails=Tile?O.rails:2*O.kits;
    const int Columns=Ballast?2:std::min(8,std::max(Rails,1));
    const double Length=O.site==solar::Site::Balcony?30.:Tile?std::min(124.,L-62.):114.;
    const double Across=Ballast?-24.:0.,Mid=Ballast?0.:-L*.5+Length*.5+6.;
    for(int I=0;I<Rails;++I){
        const double X=Across+(I%Columns-.5*(Columns-1))*9.,Z=3.9+3.6*(I/Columns);
        Pack(X,Mid,Z,{7.9,Length,3.4},Alloy);
        Pack(X,Mid,Z+1.79,{3.3,Length-.2,.19},Iron);
        for(double K:{-1.,1.}){
            Pack(X,Mid+K*(Length*.5-4.),Z+2.,{7.61,4.2,.46},Zinc);
            Pack(X,Mid+K*(Length*.5-4.),Z+2.35,{1.26,1.26,.33},Graphite);
        }
    }
    if(!Ballast){
        const int Hooks=Tile?O.roofHooks:O.kits*2;
        const int Pieces=Hooks+O.midClamps+O.endClamps+O.railJoins;
        const int Lines=std::max(1,(Pieces+7)/8);
        const double Gap=(L-Length-14.)/Lines;
        for(int I=0;I<Pieces;++I){
            const double X=(I%8-3.5)*9.,Y=L*.5-4.-Gap*(I/8+.5);
            const double Span=std::min(13.9,Gap*.83);
            const bool Hook=I<Hooks;
            Pack(X,Y,2.88,{6.5,Span,1.36},Iron);
            Pack(X-2.8,Y,4.83,{.88,Span*.72,3.66},Alloy);
            if(Hook)Pack(X-.48,Y,6.44,{5.39,Span*.36,.78},Alloy);
            else if(I<Hooks+O.midClamps)Pack(X+2.8,Y,4.83,{.88,Span*.72,3.66},Alloy);
            Beam(At(X,Y,3.44),At(X,Y,4.87),1.75,Dark,true);
        }
    }
    if(O.y2+O.y3>0){
        // A labelled pair of moulded bodies for each newly shared input.
        // Pack on top of the rail bundle, clear of the straps and ballast.
        const double Base=Rails?3.45+std::ceil(double(Rails)/Columns)*3.6:2.2;
        const double Span=std::min(Length-3.,11.9*(O.y2+O.y3));
        Pack(Across,Mid,Base+.34,{17.9,Span,.68},0xe5e2d8);
        const double Split=Span*O.y2/(O.y2+O.y3);
        PackedBranches(At(Across,Mid+(Split-Span)*.5,Base+.68),Q,17.9,Split,2,O.y2);
        PackedBranches(At(Across,Mid+Split*.5,Base+.68),Q,17.9,Span-Split,3,O.y3);
    }
    if(Bound>.01 && Rails>0){
        const double Top=2.2+std::ceil(double(Rails)/Columns)*3.6+.98;
        for(double S:{-1.,1.}){
            const double Y=Mid+S*Length*.31;
            Pack(Across,Y,Top,{9.*Columns*Bound,2.2,.34},Tie);
            for(double K:{-1.,1.})Pack(Across+K*4.5*Columns,Y,(Top+2.)*.5,{.36,2.2,Top-2.},Tie);
        }
    }
}

void UpgradePanelSkid(const solar::Build& B,const solar::UpgradeOffer& O,FVector Origin,FQuat Q,double Opening,
                      bool Lifted=false,bool Crew=false)
{
    using namespace solarpaint;
    constexpr int Kraft=0xbc8b55, Edge=0x9a683e, Strap=0x20715f;
    const auto Up=FVector::UpVector;
    const double L=solartruck::PackLength(B),W=PanelSkidWidth(B),Half=W*.5;
    const double Top=PanelSkidLevel(B,O.quantity-1)+5.;
    auto At=[&](double X,double Y,double Z){return Origin+Q.RotateVector({X,Y,Z});};
    auto Board=[&](double X,double Y,double Z,FVector Size,int Ink){Part(At(X,Y,Z),Size,Ink,Q);};
    // Same two fork lanes and 204 cm deck as the original delivery.
    for(double X:{-95.,-3.,94.}){
        Board(X,0.,1.1,{12.,L,2.2},0x9b6946);
        for(double K:{-.45,0.,.45})Board(X,L*K,5.9,{12.,L*.094,7.4},Timber);
    }
    for(int I=0;I<12;++I){
        const double Y=(L-12.)*(I/11.-.5);
        Board(0.,Y,10.8,{204.,12.,2.4},I%2?Timber:0xa5734c);
    }
    Board(0.,0.,12.5,{204.,L,1.},Edge);
    PanelKitTray(B,O,Origin,Q,Opening);
    const double Reveal=UpgradeEase(Opening,.32,.82);
    for(double S:{-1.,1.}){
        const double RimHeight=2.+(Top-15.6)*(1.-Reveal);
        Board(ModuleBay+S*(Half-.65),0.,13.+RimHeight*.5,{1.3,L,RimHeight},Kraft);
        Board(ModuleBay,S*(L*.5-.65),(Top+12.4)*.5,{W-2.6,1.3,Top-13.6},Edge);
        Board(ModuleBay,S*(B.length()*.5-5.),14.17,{W-4.,10.,2.3},White);
        const double Pad=(L-B.length())*.5-1.42;
        Board(ModuleBay,S*(L*.5-1.33-Pad*.5),(Top+12.)*.5,{W-3.,Pad,Top-14.},0xe8e5d6);
    }
    const int Layers=O.quantity-int(Lifted);
    const double Short=B.flex()?100.9:113.4;
    for(int I=0;I<Layers && Opening>.01;++I){
        const double Z=PanelSkidLevel(B,I);
        if(I==Layers-1)Panel(B,At(ModuleBay,0.,Z),Q*FQuat(Up,B.tile()?.5*UE_PI:0.));
        else Board(ModuleBay,0.,Z,{Short,B.length(),B.flex()?.26:3.},0x142434);
        for(double S:{-1.,1.}){
            // A light perimeter separator and a corner boot for each sheet
            // make the individual layers visible even on the black frame.
            Board(ModuleBay+S*Short*.48,0.,Z-(B.flex()?.73:2.08),{6.,B.length()-.5,1.08},White);
            for(double K:{-1.,1.})
                Board(ModuleBay+S*(Short*.5+.76),K*(B.length()*.5-6.),Z,
                    {1.44,11.9,B.flex()?1.33:3.18},I%2?Gold:Kraft);
        }
    }
    // Two scored lids fold back onto themselves before swinging over the
    // ends. The workers and the folded covers stay clear of the second bay.
    const double Break=UpgradeEase(Opening,.035,.23),Swing=UpgradeEase(Opening,.18,.91);
    const double Span=L*.25,Fold=Swing*UE_PI;
    for(double S:{-1.,1.}){
        auto Hinge=At(ModuleBay,S*L*.5,Top);
        FVector Grip=Hinge;
        for(int Leaf=0;Leaf<2;++Leaf){
            const double Angle=Leaf?std::max(-Fold,Fold-UE_PI):Fold;
            const auto Wing=Q*FQuat(FVector::ForwardVector,-S*Angle);
            auto Lid=[&](double X,double A,double Z){return Hinge+Wing.RotateVector({X,-S*A,Z});};
            Part(Lid(0.,Span*.5,0.),{W,Span-.06,.95},Kraft,Wing);
            if(Leaf)Part(Lid(0.,Span-1.37,.54),{W,2.6,.19},0xd2a46d,Wing);
            for(double K:{-1.,1.}){
                const double Width=Span*(1.-Break);
                if(Width>.1)Part(Lid(K*W*.313,Width*.5,.78),{2.35,Width,.35},Strap,Wing);
            }
            if(S<0. && Leaf){
                Part(Lid(0.,Span*.5,.68),{19.,26.,.28},White,Wing);
                for(int J=0;J<3;++J)
                    Part(Lid(J*1.1,Span*.5-8.+J*2.,.88),{11.-J*2.,.81,.12},Graphite,Wing);
                for(int J=-7;J<=7;++J)
                    Part(Lid(1.03*J,Span*.5+5.,.88),{J%3?.38:.77,7.,.12},Graphite,Wing);
            }
            if(!Leaf)Grip=Lid(0.,23.,3.9);
            Hinge=Lid(0.,Span,-1.16*std::sin(std::min(.5*UE_PI,Fold)));
        }
        if(Crew){
            const auto Axis=Q.RotateVector({0.,S,0.});
            const auto Side=Q.RotateVector({-S,0.,0.});
            auto Feet=Grip+Axis*50.;
            Feet.Z=Origin.Z;
            UpgradeWorker(Feet,-Axis,Grip-Side*17.,Grip+Side*17.,std::sin(UE_PI*Swing),Fold*2.,Opening);
        }
    }
}

// A vacuum spreader draws up the loose panel, then releases it after all
// edge clamps have seated. Cups stay on the glass side at any roof pitch.
void PanelSpreader(const solar::Build& B,FVector Center,FQuat Rot,double Release,int I=0)
{
    using namespace solarpaint;
    const double A=B.panelHeight(I)*.236,D=B.panelWidth(I)*.247,H=B.flex()?.12:1.52;
    const auto N=Rot.RotateVector(FVector::UpVector);
    auto At=[&](double X,double Y,double Z){return Center+Rot.RotateVector({X,Y,Z+H+Release*109.});};
    constexpr int Coat=0xe29523;
    Part(At(0.,0.,12.1),{A*2.+6.,5.6,5.1},Coat,Rot);
    for(double S:{-1.,1.}){
        Part(At(S*A,0.,8.55),{4.,2.*D+6.,3.4},Iron,Rot);
        for(double K:{-1.,1.}){
            Beam(At(S*A,K*D,0.),At(S*A,K*D,1.45),12.,Rubber,true);
            Beam(At(S*A,K*D,1.4),At(S*A,K*D,3.8),8.8,Dark,true);
            Beam(At(S*A,K*D,3.7),At(S*A,K*D,7.3),3.7,Alloy,true);
            Part(At(S*A,K*D,10.11),{5.6,5.5,2.27},Coat,Rot);
        }
    }
    const auto Pivot=At(0.,0.,18.5);
    Part(At(0.,0.,15.4),{12.,14.,5.1},Dark,Rot);
    Beam(Pivot-N*1.2,Pivot+N*2.,8.,Zinc,true);
    const auto Hook=Pivot+FVector::UpVector*23.;
    Beam(Pivot,Hook,5.2,Coat,true);
    Beam(Hook,Hook+FVector::UpVector*900.,1.58,Graphite,true);
    for(double S:{-1.,1.})
        Beam(At(S*A,0.,14.1),Hook,1.27,Dark,true);
}

// Portable lockout and test unit. Its two probes stay on the service
// board, separate from the connectors of the commissioned inverter.
void PanelTester(FVector Origin,double Time,bool Test)
{
    using namespace solarpaint;
    const auto Up=FVector::UpVector,X=FVector::ForwardVector,Y=FVector::RightVector;
    auto At=[&](double U,double V,double H){return Origin+FVector(U,V,H);};
    const double Turn=Test?1.-UpgradeEase(Time,.48,.8):UpgradeEase(Time,.23,.7);
    const bool Live=Turn<.08;
    for(double S:{-1.,1.}){
        Part(At(2.,S*17.,1.4),{49.,5.5,2.8},Dark);
        Part(At(8.,S*17.,47.),{4.3,4.3,90.},Zinc);
        Beam(At(-20.,S*17.,2.5),At(8.,S*17.,33.),3.8,Iron);
    }
    Part(At(0.,0.,86.),{13.,47.,42.},0xd5d8d6);
    Part(At(-7.,0.,86.),{1.8,43.,37.},Graphite);
    Part(At(-8.,8.,86.),{2.,17.,24.},Iron);
    Part(At(-9.1,8.,86.),{.45,12.,19.},Rim);
    const auto Toggle=At(-12.,8.,92.-12.*Turn);
    Part(Toggle,{6.2,13.,5.8},Live?Mint:Gold);
    Part(At(-8.1,-10.,96.),{.77,12.,3.8},Live?Mint:0xb34b2b);
    const double Scan=Test?UpgradeEase(Time,.12,.87):0.;
    const auto Meter=At(-28.,-10.,72.+17.*Scan);
    Part(Meter,{6.,15.,23.},0xee9524);
    Part(Meter-X*3.1,{.44,12.9,19.8},Graphite);
    Part(Meter+FVector(-3.44,0.,5.),{.44,11.3,6.},Test && Live?Mint:0x91a99c);
    for(int I=0;I<6;++I)
        Part(Meter+FVector(-3.8,-4.5+I*1.8,5.),{.18,.88,.62+3.1*UpgradeEase(Scan,.1*I,.1*I+.4)},Dark);
    Beam(Meter-X*3.-Up*4.,Meter-X*4.3-Up*4.,6.,Iron,true);
    for(double S:{-1.,1.}){
        const auto A=Meter+Y*(S*3.5)-Up*11.,End=At(-11.,-10.+S*4.,79.);
        Beam(End,End+X*3.7,3.93,Rubber,true);
        UpgradeLead(A,A-Up*30.,End-X*18.-Up*24.,End,1.06,S<0.?0xab2922:Graphite);
    }
    const auto Left=Toggle-X*3.7,Right=Meter-Y*9.;
    const auto Mid=(Left+Right)*.5;
    auto Feet=Mid-X*49.;Feet.Z=Origin.Z;
    UpgradeWorker(Feet,X,Left,Right,0.,0.,Time);
}

// Keep the rack pass separate from the glass pass. The pick-up shot
// shortens as a fraction of the longer batch sequence.
static double PanelLiftCut(int Count){return solar::roofhook::pickupCut(Count);}
static double PanelRackEnd(int Count){return PanelLiftCut(Count)+.24;}
static FVector PanelTestOrigin(FVector Ground)
{
    return Ground+FVector(24.,solartruck::TesterOffset,0.);
}
static FVector PanelSocket(const solar::Build& B,int I,double Gap=0.)
{
    const int K=solar::routing::successor(B,B.lines[I].port);
    if(K>=0)return solarpaint::P(B.local(K,9.-B.panelHeight(K)*.5,Gap,10.));
    if(B.branchCount(solar::routing::channel(B,B.lines[I].port))>1)
        return solarpaint::P(solar::routing::branchPoint(B,B.lines[I].port,Gap));
    if(solar::routing::solix(B)){
        const auto Port=solar::routing::solixPort(B,I);
        return solarpaint::P(Port.inlet(B,0,Gap,UpgradeStack(B,Port.station)));
    }
    const double Lift=UpgradeStack(B,B.multiPV()?B.stationFor(I):0);
    if(B.microPV())return solarpaint::P(solar::routing::hmsTail(B,B.lines[I].port).at(B,0,Gap,Lift));
    return solarpaint::P(solar::routing::terminal(B,B.lines[I].port,Lift+Gap));
}
// Bring the two string tails around the bottom edge for access, then
// restore the normal under-panel run as the next lead is selected.
void PanelStringBend(const solar::Build& B,int I,int K,FVector Socket,FVector Tip)
{
    using namespace solarpaint;
    const auto Line=B.route(I);
    if(!Line.valid || Line.size<2)return;
    const auto Axis=P(B.sideAxis(K)),Outside=-P(B.upAxis(K)),Above=P(B.normal(K));
    const auto Edge=P(B.center(K))+Outside*(B.panelHeight(K)*.5+1.);
    for(double S:{-1.,1.}){
        const auto A=S<0.?P(B.wireStart(K)):P(Line.points[Line.size-2]);
        const auto Bend=Edge+Axis*(S*25.);
        const auto End=S<0.?Socket-Axis*5.4:Tip+Axis*5.2;
        const auto Rear=Bend-Above*7.;
        UpgradeLead(A,A-Above*3.,Rear-Outside*20.,Rear,1.26,Rubber);
        UpgradeLead(Rear,Rear+Outside*1.6,Bend+Above*11.,End+Axis*(S*3.),1.26,Rubber);
        Beam(End+Axis*(S*3.),End,1.26,Rubber,true);
    }
    Beam(Socket-Axis*5.4,Socket,3.8,Graphite,true);
    Beam(Socket-Axis*1.1,Socket,4.2,Iron,true);
}
static bool PanelViewBuild(solar::Build& View,const solartruck::Landing& Pad)
{
    if(!solar::Build::indoor(View.unitAnchor().face))return false;
    View.mount={solar::Face::Ground,Pad.X,Pad.Y};
    return true;
}

bool PanelUpgrade(const solar::Game& G,double Progress)
{
    using namespace solarpaint;
    using Phase=solar::UpgradePhase;
    const auto& O=G.upgrade.offer;
    const auto Stage=G.upgrade.phase;
    if(!O.addPanel() || !O.valid() || Stage<=Phase::Mail || Stage==Phase::Done)return false;
    const auto& B=G.cfg;
    const auto Sequence=solar::roofhook::sequence(std::clamp(Progress,0.,1.),O.quantity,
        Stage==Phase::Place && O.site==solar::Site::Tile);
    const double T=Sequence.progress;
    const auto Up=FVector::UpVector;
    const auto Pad=solartruck::UpgradeLanding(B,true);
    const auto Ground=UpgradeGround(B,Pad);
    const auto Skid=FQuat(Up,.5*UE_PI);
    if(Stage==Phase::Delivery){
        Freight(B,G.receipt,T,0.,&O);
        return true;
    }
    if(Stage==Phase::Unpack || Stage==Phase::Isolate || Stage==Phase::Test ||
       (Stage==Phase::Place && T<PanelLiftCut(O.quantity))) PickupBay(Pad,Ground);
    if(Stage==Phase::Unpack){
        UpgradePanelSkid(B,O,Ground,Skid,T,false,true);
        return true;
    }
    if(Stage==Phase::Isolate){
        UpgradePanelSkid(B,O,Ground,Skid,1.);
        PanelTester(PanelTestOrigin(Ground),T,false);
        return true;
    }
    auto Next=B;
    if(!solar::retrofit::panelPreview(Next,O))return true;
    const double LiftCut=PanelLiftCut(O.quantity),RackEnd=PanelRackEnd(O.quantity);
    if(Stage==Phase::Place && T<LiftCut){
        const double Take=UpgradeEase(T,LiftCut*.22,LiftCut);
        const auto Center=Ground+Skid.RotateVector({ModuleBay,0.,PanelSkidLevel(B,O.quantity-1)+142.*Take});
        const auto Orientation=Skid*FQuat(Up,B.tile()?.5*UE_PI:0.);
        UpgradePanelSkid(B,O,Ground,Skid,1.,true);
        Panel(B,Center,Orientation);
        PanelSpreader(B,Center,Orientation,.18*(1.-UpgradeEase(T,0.,LiftCut*.22)));
        return true;
    }
    const int Current=std::clamp(G.upgrade.links,0,O.quantity-1);
    const bool Reconnect=Stage==Phase::Reconnect;
    solar::routing::BranchPair CutawayPair{};
    if(Reconnect) CutawayPair=solar::routing::branchPair(Next,solar::routing::channel(Next,Next.lines[O.panels+Current].port));
    const double Place=Stage==Phase::Place?T:1.;
    const double Frames=std::clamp((Place-LiftCut)/(RackEnd-LiftCut),0.,1.);
    const double Sheets=std::clamp((Place-RackEnd)/(1.-RackEnd),0.,1.)*O.quantity;
    for(int K=0;K<O.quantity;++K){
        const int I=O.panels+K;
        const auto Normal=P(Next.normal(I));
        const double Rig=std::clamp(Frames*(1.+.54*(O.quantity-1))-.54*K,0.,1.);
        if(Next.panelSite(I)==solar::Site::Tile && Rig<=0.){
            for(int J=0;J<Next.joints(I,solar::Step::Bolts);++J){
                const auto Anchor=Next.fixed(I,J,solar::Step::Bolts);
                RoofHook(Next,I,Anchor.row*.25*Next.panelHeight(I),Next.hookPosition(I,J%2?1:-1),
                    FVector::ZeroVector,Sequence.hook);
            }
            continue;
        }
        if(Rig<=0. && K>0)continue;
        const auto Drop=P(solar::roofhook::descent(Next,I,44.*(1.-UpgradeEase(Rig,.0,.68))));
        const bool Terrace=Next.panelSite(I)==solar::Site::Balcony;
        const auto Shift=Terrace?Up*(33.*(1.-UpgradeEase(Rig,.0,.68))):Drop;
        Mount(Next,I,true,nullptr,nullptr,false,Shift,Terrace);
        auto Joints=[&](solar::Step Step,double Done){
            const int Count=Next.joints(I,Step);
            for(int J=0;J<Count;++J){
                const double Tight=std::clamp(Done*Count-J,0.,1.);
                if(Tight>0.)Fastener(Next,I,J,Step,Tight>=.999,P(Next.fixed(I,J,Step).axis)*(2.*(1.-Tight)));
            }
        };
        const double Secure=UpgradeEase(Rig,.68,1.);
        Joints(solar::Step::Bolts,Secure);
        if(Next.panelSite(I)==solar::Site::Wall){
            Joints(solar::Step::WallAnchor,Secure);
            Joints(solar::Step::Brace,Secure);
        }
        if(CutawayPair.cuts(Next,I))continue;
        const double Local=std::clamp(Sheets-K,0.,1.);
        if(Terrace){
            // Retrofit jobs use the same rear hardware and approach over
            // the handrail as the first installation, one assembly at a time.
            const auto R=PoseOf(Next,I);
            const auto Center=FMath::Lerp(BalconyPass(Next,I,Local/.57),P(Next.center(I)),UpgradeEase(Local,.57,.79));
            Panel(Next,Center,R,I,true);
            for(int Side:{-1,1}){
                const double Fit=UpgradeEase(Rig,Side<0?.02:.28,Side<0?.32:.59);
                const auto Slide=P(Next.normal(I))*(-18.*(1.-Fit));
                BalconyBack(Next,I,Center+Slide,R,Side,Fit>0.,Rig>.72);
            }
            Joints(solar::Step::Clamp,UpgradeEase(Local,.79,1.));
            continue;
        }
        if(Next.panelSite(I)==solar::Site::Fence && Local<.67){
            for(int J=0;J<Next.clampCount(I);++J){
                const auto Joint=Next.fixed(I,J,solar::Step::Clamp);
                const auto A=P(Joint.pos)+Drop-Normal*5.2;
                const auto Side=P(Next.sideAxis(I))*Joint.side+P(Next.upAxis(I))*Joint.row;
                Beam(A-Side*1.6,A+Side*1.6,1.3,Gold);
                Beam(A+Side*1.6,A+Side*1.6-Up*9.,1.16,Graphite);
            }
        }
        if(Local<=0.)continue;
        const auto R=PoseOf(Next,I);
        const auto Center=P(Next.center(I))+P(solar::roofhook::descent(Next,I,93.*(1.-UpgradeEase(Local,0.,.67))));
        Panel(Next,Center,R,I,true);
        Joints(solar::Step::Clamp,UpgradeEase(Local,.67,.86));
        if(Local<1.)PanelSpreader(Next,Center,R,UpgradeEase(Local,.86,1.),I);
    }
    if(Stage==Phase::Place)return true;
    const int I=O.panels+Current;
    const int Target=solar::routing::successor(Next,Next.lines[I].port);
    const double Plug=Reconnect?UpgradeEase(T,.13,.79):1.;
    const bool Branch=Next.branchCount(solar::routing::channel(Next,Next.lines[I].port))>1;
    const double Gap=(Branch?solar::routing::BranchPair::travel:
                      solar::routing::solix(Next)?solar::routing::SolixPort::travel:Next.microPV()?3.7:13.)*(1.-Plug);
    for(int K=0;K<(Reconnect?Current+1:O.quantity);++K){
        const bool Active=Reconnect && Current==K;
        Harness(Next,O.panels+K,false,false,Active?Gap:0.,Active && Target>=0);
    }
    // The branch is at the modules, even when the station is indoors.
    if(Reconnect && Branch)return true;
    if(Reconnect){
        auto View=Next;
        const bool Indoor=Target<0 && PanelViewBuild(View,Pad);
        if(Indoor) PickupBay(Pad,Ground);
        const auto Socket=PanelSocket(View,I);
        const auto Axis=(PanelSocket(View,I,1.)-Socket).GetSafeNormal();
        const auto End=Socket+Axis*Gap;
        if(Target>=0)PanelStringBend(Next,I,Target,Socket,End);
        if(Indoor){
            // The cabinet inside a solid house is shown on the same cutaway
            // pad as the other upgrades. The actual run stays in the room.
            auto Cutaway=G;
            Cutaway.cfg=View;
            Equipment(Cutaway,true);
            if(solar::routing::solix(View)){
                SolixCutaway(View,I+1,I,Gap);
                return true;
            }
            if(View.microPV()){
                const int Slot=View.lines[I].port;
                const auto Jack=solar::routing::hmsTail(View,Slot);
                const auto Anchor=P(Jack.tie(View,UpgradeStack(View,0)));
                HMSLink(View,Slot,Gap,Plug>.998?Mint:Gold);
                for(int Pole:{-1,1}){
                    const auto Tie=Anchor+HMSPair(Pole);
                    const auto Start=P(View.unitAt(27.,Jack.face(),3.))+HMSPair(Pole);
                    UpgradeLead(Start,Start-FVector::ForwardVector*19.,Tie-FVector::UpVector*13.,
                                Tie,.62,Pole>0?0x982e23:Rubber);
                }
                return true;
            }
            const auto Return=P(View.unitAt(27.,0.,6.));
            UpgradeLead(Return,Return+Axis*103.,End+Axis*24.,End,1.26,Rubber);
        }
        if(View.microPV() || solar::routing::solix(View))return true;
        Beam(End-Axis*1.1,End+Axis*.13,1.81,Alloy,true);
        Beam(End,End+Axis*4.6,3.21,Graphite,true);
        for(int N=0;N<4;++N){
            const auto Collar=End+Axis*(.82+N*.86);
            Beam(Collar,Collar+Axis*.34,3.8,N==0?(Plug>.998?Mint:Gold):Iron,true);
        }
        Beam(End+Axis*4.6,End+Axis*5.25,2.85,UpgradeBand(O.panelStation(Current)),true);
    }
    else if(Stage==Phase::Test)PanelTester(PanelTestOrigin(Ground),T,true);
    return true;
}

static bool PanelUpgradeCamera(const solar::Game& G,double Progress,FVector& Eye,FRotator& Look,FVector& Pivot,int Spot)
{
    using namespace solarpaint;
    using Phase=solar::UpgradePhase;
    const auto& O=G.upgrade.offer;
    const auto Stage=G.upgrade.phase;
    if(!O.addPanel() || !O.valid() || Stage<=Phase::Mail || (Stage==Phase::Done && Spot>=0))return false;
    const auto& B=G.cfg;
    const auto Sequence=solar::roofhook::sequence(std::clamp(Progress,0.,1.),O.quantity,
        Stage==Phase::Place && O.site==solar::Site::Tile);
    const double T=Sequence.progress;
    const auto Pad=solartruck::UpgradeLanding(B,true);
    const auto Ground=UpgradeGround(B,Pad),Up=FVector::UpVector;
    FVector Aim=Ground+Up*62.;
    Eye=Aim+FVector(-785.,-219.,474.);
    if(Stage==Phase::Delivery && Pad.pickup) PickupArrival(Ground,T,Eye,Aim);
    else if(Stage==Phase::Delivery){
        const double Rear=solartruck::TruckY(T,Pad);
        const auto Track=solartruck::Route(solartruck::Phase(T),Rear,Pad);
        const double Gate=UpgradeEase(T,.19,.37),Follow=UpgradeEase(T,.31,.52);
        const double Roll=UpgradeEase(T,.65,.93),End=UpgradeEase(T,.931,1.);
        const auto Moving=FMath::Lerp(FVector(Pad.TruckX,Rear+210.,166.),
            Track.Center+Track.Forward()*53.+Up*(solartruck::DeckHeight(T)*(1.-Roll)+81.),Gate);
        const auto Camera=Moving+FVector(690.-795.*Roll,-1480.+743.*Gate,489.-139.*Follow);
        Eye=FMath::Lerp(Camera,Eye,End);
        Aim=FMath::Lerp(Moving,Aim,End);
    }
    else if(Stage==Phase::Isolate || Stage==Phase::Test){
        Aim=PanelTestOrigin(Ground)+FVector(-26.,-3.,109.);
        Eye=Aim+FVector(-206.,-289.,96.);
    }
    else if(Stage==Phase::Unpack){
        Aim=Ground+FVector(0.,-23.,66.);
        Eye=Aim+FVector(-475.,-872.,576.);
    }
    else if(Stage==Phase::Place && T<PanelLiftCut(O.quantity)){
        const double Cut=PanelLiftCut(O.quantity),Rise=UpgradeEase(T,Cut*.22,Cut);
        Aim=Ground+FVector(0.,ModuleBay,PanelSkidLevel(B,O.quantity-1)+26.+56.*Rise);
        Eye=Aim+FVector(-765.-130.*Rise,-242.,435.-111.*Rise);
    }
    else{
        auto View=B;
        if(Stage!=Phase::Done && !solar::retrofit::panelPreview(View,O))return false;
        if(O.panels<0 || O.panels+O.quantity>View.count)return false;
        if(Sequence.hook<1.){
            const int I=O.panels;
            const auto Anchor=View.fixed(I,0,solar::Step::Bolts);
            const auto Seat=solar::roofhook::locate(View,I,Anchor.row*.25*View.panelHeight(I),View.hookPosition(I,-1));
            const auto WorkPoint=View.local(I,Seat.seam+14.,Seat.trough,-2.);
            Aim=P(WorkPoint);
            Eye=P(solar::roofhook::camera(View,I,WorkPoint,true));
        }
        else if(Stage==Phase::Reconnect){
            const int I=O.panels+std::clamp(G.upgrade.links,0,O.quantity-1);
            const int Target=solar::routing::successor(View,View.lines[I].port);
            if(Target>=0){
                Aim=PanelSocket(View,I,3.5);
                Eye=Aim+P(View.normal(Target))*76.-P(View.upAxis(Target))*42.-P(View.sideAxis(Target))*13.;
            }else if(View.branchCount(solar::routing::channel(View,View.lines[I].port))>1){
                const auto Shot=solar::routing::branchPair(View,solar::routing::channel(View,View.lines[I].port)).view();
                Aim=P(Shot.aim);
                Eye=P(Shot.eye);
            }else{
                PanelViewBuild(View,Pad);
                const double Pitch=std::max(0.,View.inclination(View.unitAnchor().face))*solar::rad;
                Aim=PanelSocket(View,I,3.5);
                Eye=Aim+P(View.unitAt(-109.,-49.,48.+109.*std::tan(Pitch)))-P(View.unitAt(0.,0.,0.));
                if(solar::routing::solix(View)){
                    const auto Shot=solar::routing::solixView(View,I,false,true,UpgradeStack(View,View.stationFor(I)));
                    Aim=P(Shot.aim);
                    Eye=P(Shot.eye);
                }else if(View.microPV()){
                    const auto Jack=solar::routing::hmsTail(View,View.lines[I].port);
                    Aim=PanelSocket(View,I,.4);
                    Eye=Aim+P(View.unitAt(-47.,Jack.sign()*7.,14.))-P(View.unitAt(0.,0.,0.));
                }else if(View.unitAnchor().face==solar::Face::Terrace)
                    Eye=Aim+FVector(-std::min(86.,View.unitAnchor().u-14.),-12.,104.);
            }
        }else{
            // Frame only the delivery during assembly. At handover the HUD
            // brackets the entire installed array, including earlier orders.
            const int First=O.panels;
            const bool Complete=Stage==Phase::Done;
            const int Begin=Complete?0:First,End=Complete?View.count:First+O.quantity;
            const bool Mixed=Complete && View.panelCountOn(View.panelSite(First))<View.count;
            const auto N=P(View.normal(First)),Across=P(View.sideAxis(First));
            const double Lift=Stage==Phase::Place?93.:0.;
            const double Angle=O.quantity>1?.26:.45;
            // A rotated garden module need not face the same way as the house.
            const auto D=Mixed?FVector(-1.,-.12,1.10).GetSafeNormal():
                (N-P(View.run(First))*Angle-Across*.22+Up*.44).GetSafeNormal();
            const auto Right=FVector::CrossProduct(Up,-D).GetSafeNormal();
            const auto Above=FVector::CrossProduct(D,Right);
            auto Corners=[&](auto Visit){
                for(int I=Begin;I<End;++I)
                    for(double X:{-1.,1.})for(double Y:{-1.,1.})for(double H:{-15.,Lift+15.})
                        Visit(P(View.local(I,X*.5*View.panelHeight(I),Y*.5*View.panelWidth(I),H)));
                if(Lift>0. && O.site==solar::Site::Balcony)
                    for(int I=First;I<First+O.quantity;++I)
                        for(double Position:{0.,.45,.78,1.})for(double X:{-1.,1.})for(double Y:{-1.,1.})
                            Visit(BalconyPass(View,I,Position)+P(View.local(I,X*.5*View.panelHeight(I),Y*.5*View.panelWidth(I),0.)-View.center(I)));
            };
            Aim=P(View.center(First));
            double MinX=0.,MaxX=0.,MinY=0.,MaxY=0.;
            Corners([&](FVector Point){
                const double X=FVector::DotProduct(Point-Aim,Right),Y=FVector::DotProduct(Point-Aim,Above);
                MinX=std::min(MinX,X);MaxX=std::max(MaxX,X);
                MinY=std::min(MinY,Y);MaxY=std::max(MaxY,Y);
            });
            Aim+=Right*((MinX+MaxX)*.5)+Above*((MinY+MaxY)*.5);
            double Distance=330.;
            Corners([&](FVector Point){
                const auto Delta=Point-Aim;
                const double Horizontal=FVector::DotProduct(Delta,Right);
                const double Vertical=FVector::DotProduct(Delta,Above);
                const double Fit=std::max(std::abs(Horizontal)/(Horizontal<0.?334.:275.),std::abs(Vertical)/244.);
                Distance=std::max(Distance,1477.*Fit+FVector::DotProduct(Delta,D));
            });
            Eye=Aim+D*Distance;
        }
    }

    if(Pad.pickup && (Stage<=Phase::Isolate || (Stage==Phase::Place && T<PanelLiftCut(O.quantity))))
        PickupEye(Ground,Aim,Eye);
    if(!Pad.pickup && Stage==Phase::Delivery) solartruck::DeliverySight(B,Aim,Eye);
    Pivot=Aim; Look=(Aim-Eye).Rotation();
    return true;
}
