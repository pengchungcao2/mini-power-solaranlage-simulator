// Top-down room plan for live placement and read-only comparisons.
// Life owns moved appliances. A design-only snapshot has no live state.
void ASolarHUD::FloorView(const solar::Build& B,const solar::Life* Occupant,solar::Face FloorId,
                           bool Technical,float OriginX,float OriginY,float AreaWidth,float AreaHeight)
{
    using namespace solarui;
    const auto& Plan=B.design;
    const int Storey=int(FloorId==solar::Face::OG);
    const solar::FloorViewport PlanMap(Plan,OriginX,OriginY,AreaWidth,AreaHeight);
    const float L=PlanMap.L,T=PlanMap.T,R=PlanMap.R,D=PlanMap.D;
    const bool Large=AreaHeight>400.f;
    const bool Placing=Occupant && Occupant->room.placing();
    const int Selection=Large && Occupant && !Placing?Occupant->room.selected:-1;
    const bool Rooms=false;
    const int UnderMouse=-1;
    const auto Mark=Placing && !Occupant->fits(B)?Warn:Mint;
#include "SolarFloorObjects.inl"
    if(Technical)
    {
        const float Metre=float(100.*PlanMap.scale);
        for(int I=1;100*I<Plan.roomWidth;++I)
            PlanBox(L+I*Metre-.5f,T,I%5?1.f:1.6f,D-T,I%5?Soft:Snow);
        for(int I=1;100*I<Plan.roomDepth;++I)
            PlanBox(L,D-I*Metre-.5f,R-L,I%5?1.f:1.6f,I%5?Soft:Snow);
        const float Offset=std::min(13.f,(T-OriginY)*.5f);
        Line(L,D+Offset,R,D+Offset,1.3f,Snow);
        Line(L-Offset,T,L-Offset,D,1.3f,Snow);
        for(float A:{L,R}) Line(A,D+Offset-3,A,D+Offset+3,1.3f,Snow);
        for(float A:{T,D}) Line(L-Offset-3,A,L-Offset+3,A,1.3f,Snow);
        if(T-OriginY>=22.f)
            Label((L+R)*.5f,T-std::min(27.f,T-OriginY),Num(Plan.roomWidth*.01,2)+TEXT(" × ")+
                Num(Plan.roomDepth*.01,2)+TEXT(" m"),Large?16.f:13.f,Soft,std::min(AreaWidth-4.f,200.f),true);
    }
    DrawStructure();
    if(Plan.custom)
    {
        for(int I=0;I<int(Plan.walls.size());++I) DrawWall(Plan.walls[I],I,false);
    }
    else
    {
        // Classic saves have neither an editable partition list nor movable
        // room furniture. Keep the same reserved bays as presetSpace().
        const bool Living=FloorId==solar::livingFloor(B);
        for(const auto& Part:solar::apartment::dividers)
        {
            const float X=PlanMap.px(Part.lo),Y=PlanMap.py(Part.right);
            const float W=PlanMap.px(Part.hi)-X,H=PlanMap.py(Part.left)-Y;
            PlanBox(X-1,Y-1,W+2,H+2,Outline);
            PlanBox(X,Y,W,H,WallColour);
        }
        auto BuiltIn=[&](const solar::Furniture& Bounds,int Kind,int Turns,bool Mirrored=false)
        {
            solar::RoomDevice Fixed(Kind,FloorId);
            Fixed.x=(Bounds.left+Bounds.right)*.5;
            Fixed.y=(Bounds.lo+Bounds.hi)*.5;
            Fixed.turn=Turns;
            if(Mirrored)
            {
                Fixed.x=solar::apartment::mirrorX-Fixed.x;
                Fixed.y=-Fixed.y;
                Fixed.turn=(Turns+2)%4;
            }
            DrawApp(Fixed,-2,false,&Bounds);
        };
        if(Living)
        {
            BuiltIn(solar::living[0],solar::counterKind,0);
            BuiltIn(solar::living[3],solar::sideboardKind,3);
        }
        BuiltIn(solar::living[1],solar::consoleKind,0);
        BuiltIn(solar::living[2],solar::plantKind,0);
        BuiltIn(solar::living[4],solar::diningKind,0);
        BuiltIn(solar::living[5],9,2);
        BuiltIn(solar::living[6],solar::rugTableKind,0);
        constexpr int SuiteKinds[]={solar::bedKind,solar::wardrobeKind,solar::nightstandKind,
            solar::counterKind,solar::diningChairKind,10,solar::plantKind};
        constexpr int Turns[]={3,0,3,2,0,0,0};
        static_assert(std::size(SuiteKinds)==std::size(solar::apartment::suites));
        for(int I=0;I<int(std::size(SuiteKinds));++I)
            BuiltIn(solar::apartment::suites[I],SuiteKinds[I],Turns[I],!Living);
    }
    const int Count=Occupant?Occupant->items():Plan.custom?int(Plan.apps.size()):solar::roomDefaults;
    for(int I=0;I<Count;++I)
    {
        if(Placing && Occupant->room.slot==I) continue;
        if(Occupant) DrawApp(Occupant->apps[I],I,false);
        else if(Plan.custom) DrawApp(Plan.apps[I],I,false);
        else DrawApp(solar::RoomDevice(I,solar::livingFloor(B)),I,false);
    }
    if(Placing) DrawApp(Occupant->room.preview,-1,true);
    if(!Large || !Occupant || Placing) return;

    // Numbers match the appliance list. Prioritise the current selection on
    // a dense plan, without moving a badge onto a different pick target.
    struct Badge {float x,y;};
    Badge Used[solar::roomCapacity];
    int Shown=0;
    for(int Step=-1;Step<Occupant->installed;++Step)
    {
        const int I=Step<0?Selection:Step;
        if(I<0 || I>=Occupant->installed || (Step>=0 && I==Selection)) continue;
        const auto& Device=Occupant->apps[I];
        if(Device.floor!=FloorId) continue;
        const float X=PlanMap.px(Device.y),Y=PlanMap.py(Device.x);
        bool Clear=true;
        for(int J=0;J<Shown;++J)
            if(std::abs(X-Used[J].x)<23.f && std::abs(Y-Used[J].y)<23.f) {Clear=false;break;}
        if(!Clear) continue;
        Used[Shown++]={X,Y};
        Round(X-11,Y-11,22,22,11,I==Selection?Gold:Ink);
        Label(X,Y-8,FString::Printf(TEXT("%d"),I+1),15,I==Selection?OnFill:Snow,20,true);
    }
}
