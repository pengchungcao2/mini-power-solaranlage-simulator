// Common centimetre geometry for 2D and 3D drawings. A valid wall drag
// substitutes one segment without copying the plan or changing its state.
auto DrawDoorPaths=[&](const solar::HouseDesign& DoorLayout,solar::Face DoorFloor,const auto& EmitDoor,
                       const solar::Partition* DraftWall=nullptr,int DraftIndex=-1)
{
    namespace DoorSpace=solar::apartment;
    const int StoredWalls=int(DoorLayout.walls.size());
    const int DrawnWalls=StoredWalls+int(DraftWall && DraftIndex<0);
    auto WallAt=[&](int WallIndex)->const solar::Partition&
    {
        if(DraftWall && (WallIndex==DraftIndex || WallIndex==StoredWalls)) return *DraftWall;
        return DoorLayout.walls[WallIndex];
    };
    // The swing is a drafting mark, not a physical leaf. Draw it
    // only where a full sweep and the lining have free floor space.
    using Passage=solar::Partition;
    constexpr double Reach=Passage::opening*.5;
    constexpr double Jamb=Passage::width*.5;
    solar::Furniture Reserved[solar::maxWalls];
    int Reservations=0;
    for(int OpeningIndex=0;OpeningIndex<DrawnWalls;++OpeningIndex)
    {
        const auto& Opening=WallAt(OpeningIndex);
        if(Opening.floor!=DoorFloor || Opening.door<=0.) continue;
        const double Axis=Opening.start()+Opening.door;
        auto Clear=[&](double Side)
        {
            const double Out=Side*(Jamb+Reach);
            const double X=Opening.alongX?Axis:Opening.x+Out;
            const double Y=Opening.alongX?Opening.y+Out:Axis;
            constexpr double Pad=Reach+2.;
            if(!DoorSpace::inside(DoorLayout,X,Y,Pad,Pad) || DoorSpace::fixed(B,DoorLayout,X,Y,Pad,Pad) ||
               DoorSpace::collisionWithUnit(B,DoorFloor,X,Y,Pad,Pad) ||
               !DoorSpace::deviceFits(DoorLayout.apps.data(),int(DoorLayout.apps.size()),-1,DoorFloor,X,Y,Pad,Pad))
                return false;
            for(int OtherIndex=0;OtherIndex<DrawnWalls;++OtherIndex)
            {
                const auto& Other=WallAt(OtherIndex);
                if(OtherIndex!=OpeningIndex && Other.floor==DoorFloor && DoorSpace::blocked(Other,X,Y,Pad,Pad))
                    return false;
            }
            for(int N=0;N<Reservations;++N)
                if(Reserved[N].overlaps(X,Y,Pad,Pad)) return false;
            if(Reservations==solar::maxWalls) return false;
            Reserved[Reservations++]=DoorSpace::box(X,Y,Pad,Pad);
            return true;
        };
        const double Side=Clear(-1.)?-1.:Clear(1.)?1.:0.;
        if(!Side) continue;
        auto TraceLeaf=[&](double U,double V,double NextU,double NextV,double Pen)
        {
            if(Opening.alongX) EmitDoor(U,Opening.y+Side*V,NextU,Opening.y+Side*NextV,Pen);
            else EmitDoor(Opening.x+Side*V,U,Opening.x+Side*NextV,NextU,Pen);
        };
        constexpr double SweepRadius=Passage::opening-4.;
        const double Pivot=Axis-Reach+2.;
        TraceLeaf(Pivot,Jamb,Pivot,Jamb+SweepRadius,4.);
        double PrevU=Pivot+SweepRadius,PrevV=Jamb;
        for(int K=1;K<=10;++K)
        {
            const double Angle=K*9.*solar::rad;
            const double U=Pivot+SweepRadius*std::cos(Angle),V=Jamb+SweepRadius*std::sin(Angle);
            TraceLeaf(PrevU,PrevV,U,V,2.8);
            PrevU=U; PrevV=V;
        }
    }
};
