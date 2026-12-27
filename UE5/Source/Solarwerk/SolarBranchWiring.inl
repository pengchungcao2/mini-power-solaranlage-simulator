// The STREAM cabinet takes just the two common plugs.
void YPlug(FVector End,FVector Axis,int Polarity,int Status)
{
    using namespace solarpaint;
    const int Band=Polarity>0?0xc63829:0x151719;
    Beam(End-Axis*.48,End+Axis*.42,1.05,Alloy,true);
    Beam(End,End+Axis*3.13,1.54,Graphite,true);
    Beam(End+Axis*.24,End+Axis*.84,1.82,Status,true);
    for(double Z:{1.23,1.8,2.37})
        Beam(End+Axis*Z,End+Axis*(Z+.31),1.79,0x35383c,true);
    Beam(End+Axis*2.83,End+Axis*3.31,1.65,Band,true);
    Beam(End+Axis*3.29,End+Axis*3.74,1.03,Rubber,true);
}
void YOutlet(FVector Socket,FVector Axis,FVector Side,double Seat,int Status)
{
    using namespace solarpaint;
    for(int Polarity:{-1,1}){
        const auto Base=Socket+Side*(1.55*Polarity);
        const auto End=Base+Axis*(8.4*(1.-Seat));
        YPlug(End,Axis,Polarity,Status);
        const int Ink=Polarity>0?0xa03223:Rubber;
        Beam(End+Axis*3.67,Socket+Axis*16.69+YOffset(Polarity),.75,Ink,true);
        Beam(Base-Axis*.67,Base-Axis*.24,2.04,Status,true);
    }
}
// Fixed mating offset. pairSpan separates the jackets on diagonal runs.
static FVector YOffset(int Pole)
{
    return FVector(.37,.45,.17)*Pole;
}

void YAssembly(const solar::routing::BranchPair& Pair)
{
    using namespace solarpaint;
    const auto Axis=P(Pair.axis),Side=P(Pair.side);
    const auto Q=FRotationMatrix::MakeFromZX(Axis,Side).ToQuat();
    for(int Pole:{-1,1}){
        const auto Root=P(Pair.outlet(Pole));
        YConnector(Root,Q,Pair.ways,Pole);
        const auto Coupling=Root-Axis*YCommonReach;
        const bool Male=Pole<0;
        YHousing(Coupling,Q,1.,Male,1.);
        const auto Tail=Coupling-Axis*HMSLength(Male);
        const auto Common=P(Pair.center)+YOffset(Pole)-Axis*YJacketJoin;
        SolixCurve(Tail,Tail-Axis*1.65,Common+Axis*.61,Common,.73,Pole>0?0xa03223:Rubber,5);
    }
}

// One panel contributes only its own lead up to the splitter. Keep every
// exterior waypoint and the existing rail segment. The last few cm are
// flexible so each keyed plug can be seated independently.
void YLeg(const solar::Build& B,const solar::routing::JacketClearance& Clearance,int I,const solar::routing::BranchPair& Pair,
          double Gap,bool Active,bool Plan,bool Draft,int SeatedPole)
{
    using namespace solarpaint;
    const auto Line=B.route(I);
    const auto Axis=P(Pair.axis);
    const auto Q=FRotationMatrix::MakeFromZX(Axis,P(Pair.side)).ToQuat();
    const int Slot=B.lines[I].port;
    for(int Pole:{-1,1}){
        const auto Offset=P(Pair.jacket(Slot,Pole));
        const double Open=SeatedPole==Pole?0.:Gap;
        const int Band=Open>0. || (Active && SeatedPole!=Pole)?Gold:Mint;
        const int Ink=!Line.valid?0xb9553c:Active && Plan?(Draft?Gold:0x438472):Pole>0?0xa03223:Rubber;
        const double D=Plan && Active?.85:.71;
        for(int J=1;J<Line.size;++J){
            if(J==Line.rail)continue;
            const auto A=P(Line.points[J-1])+Offset,Z=P(Line.points[J])+Offset;
            if(J+1!=Line.size || !Line.valid){
                JacketBeam(Clearance,{A.X,A.Y,A.Z},{Z.X,Z.Y,Z.Z},D,Ink);
                continue;
            }
            const auto Tip=P(Pair.inlet(Slot,Pole,Open));
            const bool Male=Pole>0;
            YHousing(Tip,Q,-1.,Male,1.,Band);
            const auto Path=Pair.approach(Line.points[J-1],Slot,Pole,Open,HMSLength(Male));
            auto Last=A;
            Path.trace([&](solar::V Point){
                const auto Next=P(Point);
                const auto Extra=(Next-Last).GetSafeNormal()*.045;
                const auto From=Last-Extra,To=Next+Extra;
                if((Next-Last).SizeSquared()>.00001) JacketBeam(Clearance,{From.X,From.Y,From.Z},{To.X,To.Y,To.Z},D,Ink);
                Last=Next;
            });
            if(Active && !Plan){
                Beam(P(Path.tail)+Axis*.18,P(Path.tail)+Axis*.84,1.28,Band,true);
                Beam(P(Path.tail)+Axis*.85,P(Path.tail)+Axis*1.27,1.13,Ink,true);
            }
        }
    }
}
