// The same mating surfaces are used on a roof, in the apartment cutaway
// and when servicing a stack. None of the following edits a paid circuit.
using FSolixPort=solar::routing::SolixPort;

// A facade bracket has two uprights all the way up to the head. Enter
// the gap in front of the uprights before crossing their Y coordinates.
// The raised STREAM rail also needs a horizontal approach over the lid.
static void ClearStorageWall(const solar::Build& B,int I,solar::Wire& Line)
{
    if(solar::routing::pairedPV(B) || B.unitAnchor().face!=solar::Face::Facade) return;
    // A taller HB-4020 AC or STREAM 5000 has posts above the original
    // entry. Follow their edges before turning across the raised head.
    if((B.unit==6 || B.unit==16) && B.packs>0){
        solar::routing::clearSidePosts(B,Line,I,UpgradeStack(B,0));
        return;
    }
    if((B.unit!=2 && B.unit!=4) || Line.size<4 || Line.size>=191) return;
    const auto Base=B.unitPos(),Outer=Line.points[Line.size-4]-Base;
    const auto Entry=Line.points[Line.size-3]-Base;
    const auto End=Line.points[Line.size-1];
    if(std::abs(Entry.x-21.5)>.01 || std::abs(Entry.z-73.)>.01) return;
    const double Lane=-33.8-1.65*B.inputFor(I);
    Line.size-=3;
    Line.add(B.unitAt(19.25,Outer.y,Outer.z));
    Line.add(B.unitAt(19.25,Lane,Entry.z));
    Line.add(B.unitAt(19.25,Lane,4.35));
    Line.add(End);
}

// Keep paid routes, hand-placed bends and socket positions unchanged.
// Only the drawn floor segments need clearance from the two 43 cm runners
// and their rear posts. Solve on the plane of the stand, including a
// neighbour in dual-HMS sets. The margin covers the rounded jacket bends.
static void ClearRackFeet(const solar::Build& B,solar::Wire& Line)
{
    if((!B.microPV() && !solar::routing::solix(B) &&
        B.unit!=3 && B.unit!=7 && B.unit!=16) ||
       B.unitAnchor().face==solar::Face::Facade || solar::routing::pairedPV(B) || Line.size<2) return;
    const auto Base=B.unitPos(),Axis=B.unitAt(1.,0.,0.)-Base,Up=B.unitAt(0.,0.,1.)-Base;
    solar::routing::Strip Feet;
    for(int S=0;S<B.stationCount();++S){
        const double Offset=B.stationOffset(S);
        // The 4020 AC carries its battery on a 56 cm tray at floor level.
        if(B.stationUnit(S)==solar::solarbankMaxUnit) Feet.blocks[Feet.count++]={-20.5,22.5,Offset-37.,Offset+37.};
        else if(B.unit==6) Feet.blocks[Feet.count++]={-24.65,24.65,-30.,30.};
        else for(double Side:{-16.,16.})
            Feet.blocks[Feet.count++]={-24.65,24.65,Offset+Side-5.8,Offset+Side+5.8};
    }
    auto Pin=[&](solar::V V){return solar::routing::Pin{(V-Base).dot(Axis),V.y-Base.y};};
    // A user bend can be *inside* the expanded post. A visibility graph
    // cannot leave that point. Slide just the display pin to the nearest
    // free edge, before computing the two incident segments together.
    for(int K=std::max(1,Line.rail+1);K+1<Line.size;++K){
        auto& Point=Line.points[K];
        const double Z=(Point-Base).dot(Up);
        if(Z<0. || Z>=7.)continue;
        for(int J=0;J<Feet.count;++J){
            const auto& R=Feet.blocks[J];
            const auto A=Pin(Point);
            if(A.s<=R.lo || A.s>=R.hi || A.y<=R.left || A.y>=R.right) continue;
            const double X=A.s<(R.lo+R.hi)*.5?R.lo-A.s:R.hi-A.s;
            const double Y=A.y<(R.left+R.right)*.5?R.left-A.y:R.right-A.y;
            Point=Point+(std::abs(X)<std::abs(Y)?Axis*X:solar::V{0.,Y,0.});
        }
    }
    solar::Wire Safe;
    for(int K=0;K<Line.size;++K){
        const auto Point=Line.points[K];
        if(K>0 && K>Line.rail){
            const auto Prev=Line.points[K-1];
            const double A=(Prev-Base).dot(Up),Z=(Point-Base).dot(Up);
            if(A>=0. && A<7. && Z>=0. && Z<7. && !Feet.visible(Pin(Prev),Pin(Point))){
                solar::Wire Detour;
                if(Feet.connect(Detour,Pin(Prev),Pin(Point)))
                    for(int J=0;J+1<Detour.size;++J){
                        const auto Corner=Detour.points[J];
                        Safe.add(B.unitAt(Corner.x,Corner.y,3.8));
                    }
            }
        }
        Safe.add(Point);
        if(K==Line.rail) Safe.rail=Safe.size-1;
        if(K==Line.indoorFrom) Safe.indoorFrom=Safe.size-1;
    }
    if(Safe.valid) Line=Safe;
}

void SolixCurve(FVector Start,FVector A,FVector B,FVector End,double D,int Tone,int Count)
{
    auto Last=Start;
    for(int K=1;K<=Count;++K){
        const double U=double(K)/Count,V=1.-U;
        const auto Next=Start*(V*V*V)+A*(3.*V*V*U)+B*(3.*V*U*U)+End*(U*U*U);
        const auto Extra=(Next-Last).GetSafeNormal()*(D*.082);
        Beam(Last-Extra,Next+Extra,D,Tone,true);
        Last=Next;
    }
}

// The catalogue housings are longer than the old service plugs. Leave
// space for the glands even at full travel. This support point belongs
// to the drawing only, never to the paid route.
static FVector SolixRelief(const solar::Build& B,const FSolixPort& Port,double Lift,int Pole)
{
    const auto Side=Port.onRight()?-FVector::RightVector:FVector::RightVector;
    // At the turn across the cabinet a purely lateral offset would let
    // one jacket cut through the other. Stagger them vertically as well.
    const auto Across=solarpaint::Tilt(B.unitInclination()).RotateVector(FVector(.52,0.,.42));
    return solarpaint::P(Port.sleeve(B,Lift))-Side*FSolixPort::travel+Across*Pole;
}

// The moving and fixed halves share a separate relief for each polarity.
void SolixPlugs(const solar::Build& B,const FSolixPort& Port,double Gap,int Status)
{
    using namespace solarpaint;
    const double Lift=UpgradeStack(B,Port.station);
    const auto Side=Port.onRight()?-FVector::RightVector:FVector::RightVector;
    const auto Q=Tilt(B.unitInclination());
    const auto Along=Q.RotateVector(FVector::ForwardVector),Up=Q.RotateVector(FVector::UpVector);
    const auto Key=Port.sun()?(Up*solar::Sun500::poleX-Along*solar::Sun500::poleZ).GetSafeNormal():Up,Axis=Side;
    for(int Pole:{-1,1}){
        const auto Face=P(Port.seat(B,Pole,Gap,Lift));
        const bool Nose=Pole<0;
        MC4Half(Face,Axis,Key,Nose,false,1.,0,Pole>0?0xab4231:0x8597ae,Pole,true,Gap<.01);
        const auto Tail=Face-Axis*solar::connector::shoulder(Nose);
        // Keep the selection cue on the stationary cabinet socket only.
        if(Status==Gold && Gap>.01){
            const auto PortRim=P(Port.seat(B,Pole,0.,Lift));
            Beam(PortRim+Side*.27,PortRim+Side*.16,2.07,Gold,true);
        }
        const auto End=SolixRelief(B,Port,Lift,Pole);
        const double Len=std::min(2.72,.4*(Tail-End).Size());
        SolixCurve(Tail,Tail-Axis*Len,End+Axis*Len,End,.64,PVJacket(Pole),6);
    }
}

// Above the low saddle, each incoming cord bends out of the way of the
// next row. Cable entry and all manually drawn bends stay where the
// player put them. The right cheek remains clear for the AC coupling.
void SolixTail(const solar::Build& B,const FSolixPort& Port,double Gap,int Status,bool Loose)
{
    using namespace solarpaint;
    const auto Q=Tilt(B.unitInclination());
    const auto Up=Q.RotateVector(FVector::UpVector),Side=Port.onRight()?-FVector::RightVector:FVector::RightVector;
    const double Lift=UpgradeStack(B,Port.station);
    const auto Foot=P(Port.foot(B));
    // The fourth-generation sockets sit farther across the cheek. The
    // top three descents clear the bottom plug before returning to the
    // original four cable clips.
    const bool AroundLower=Port.model==4 && Port.pin<3;
    const auto Out=Q.RotateVector(FVector::ForwardVector)*(AroundLower?1.6:0.);
    for(int Pole:{-1,1}){
        const auto Join=SolixRelief(B,Port,Lift,Pole);
        const auto Base=Foot+YOffset(Pole);
        const auto Drop=Base+Out+Up*(Port.z()+Lift-4.35-6.8);
        const auto Bend=Drop+Up*4.4-Side*7.8;
        const int Jacket=PVJacket(Pole);
        SolixCurve(Join,Join-Side*3.25,Bend-Side*3.9+Up*1.9,Bend,.64,Jacket,7);
        SolixCurve(Bend,Bend+Side*3.1-Up*1.7,Drop+Up*2.7,Drop,.64,Jacket,6);
        if(AroundLower){
            const double LastZ=Port.z()+Lift-FSolixPort::row(Port.model,Port.pin)+FSolixPort::row(Port.model,3);
            const auto Upper=Base+Out+Up*(LastZ-4.35-4.);
            const auto Lower=Base+Up*(LastZ-4.35-8.);
            Beam(Drop,Upper,.64,Jacket,true);
            SolixCurve(Upper,Upper-Up*1.8,Lower+Up*1.8,Lower,.64,Jacket,6);
            Beam(Lower,Base,.64,Jacket,true);
        }else Beam(Drop,Base,.64,Jacket,true);
        Beam(Join+Side*.26,Join-Side*.36,.82,Graphite,true);
    }
    const double Shelf=B.solarbankMax()?5.:Port.station?13.:Port.sun()?solar::Sun500::shelf:Port.model==4?14.:18.;
    const auto Clip=Foot+Up*(Shelf-4.35-.57);
    Beam(Clip-Up*.58,Clip+Up*.58,1.49,Iron,true);
    if(B.solarbankMax()){
        // The MAX drop sits 24 mm outside the folded tray. Return the
        // clip over its lip and down to the actual 30 mm support plane.
        Part(Clip+Side*1.875,{1.14,2.55,.78},Iron,Q);
        Part(Clip+Side*2.85-Up*.91,{1.14,.6,1.04},Iron,Q);
    }else Part(Clip+Side*1.11,{1.14,1.68,.78},Iron,Q);
    Beam(Foot-Up*.58,Foot+Up*.58,1.92,Iron,true);
    if(!Loose)SolixPlugs(B,Port,Gap,Status);
}

// In the exterior service shot, the indoor cabinet stands on a cutaway.
// Terminate the visible drops at its floor without redrawing the house run.
void SolixCutaway(const solar::Build& B,int Count,int Active=-1,double Gap=0.)
{
    using namespace solarpaint;
    for(int I=0;I<Count;++I){
        if(!solar::routing::tail(B,B.lines[I].port))continue;
        const auto Port=solar::routing::solixPort(B,I);
        SolixTail(B,Port,I==Active?Gap:0.,I==Active && Gap>.008?Gold:0,false);
        const auto Foot=P(Port.foot(B));
        for(int Pole:{-1,1}){
            const auto Start=Foot+YOffset(Pole);
            Beam(Start,FVector(Start.X,Start.Y,Foot.Z-4.35),.64,PVJacket(Pole),true);
        }
    }
}
