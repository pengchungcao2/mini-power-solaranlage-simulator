const bool Rooms=SiteEdit.page==2;
const int Storey=SiteEdit.floor;
const auto FloorId=Storey?solar::Face::OG:solar::Face::EG;
const auto OtherFloor=Storey?solar::Face::EG:solar::Face::OG;
if(Tapped(hp::storey(1-Storey)) || Press(EKeys::F))
{
    if(!B.has(OtherFloor)) { Message(TEXT("Dieses Zuhause hat nur eine Wohnetage.")); return; }
    SiteEdit.floor=1-Storey;
    Editor.selected=-1;
    Editor.drawing=false;
    RefreshHouseModel();
    return;
}
if(Rooms)
{
    if(Tapped(hp::draw))
    {
        Editor.drawing=!Editor.drawing;
        Editor.selected=-1;
        if(Editor.preview) { Editor.preview=false; RefreshHouseModel(); }
        return;
    }
    if(Tapped(hp::snap)) { Editor.snap=!Editor.snap; return; }
    for(int I=0;I<3;++I) if(Tapped(hp::preset(I)))
    {
        ChangeHouse([&]()
        {
            if(!Plan.preset(B,FloorId,I)) return false;
            Editor.drawing=false; Editor.selected=-1;
            return true;
        },TEXT("Möbel versperren die neuen Wände. Erst umstellen."));
        return;
    }
    for(int I=0;I<6;++I) for(int R=4;R<6;++R) if(Tapped(hp::sample(I,R)))
    {
        auto& Tone=R==4?Plan.floorStyle[Storey]:Plan.wallStyle[Storey];
        if(Tone!=I) ChangeHouse([&](){Tone=I; return true;},nullptr);
        return;
    }
    if(Tapped(hp::indoorReset) || Tapped(hp::classic))
    {
        ChangeHouse([&]()
        {
            if(Tapped(hp::classic)) { Plan.classic(); B.independentRooms=false; SiteEdit.page=0; }
            else if(!Plan.restore(B)) return false;
            Editor.resetSelection();
            return true;
        },TEXT("Der Grundriss konnte nicht zurückgesetzt werden."));
        return;
    }
}
else
{
    if(Tapped(hp::catalogue) || Tapped(hp::electric))
    {
        Editor.furniture=Tapped(hp::catalogue);
        return;
    }
    int& Group=Editor.furniture?Editor.furniturePage:Editor.category;
    if(Change(hp::category))
    {
        Group=Cycle(Group,Change(hp::category),Editor.furniture?solar::furniturePages:solar::roomPages);
        return;
    }
    for(int I=0;I<(Editor.furniture?solar::furnitureRows:solar::roomRows);++I)
        if(Tapped(hp::object(I,Editor.furniture)))
        {
            const int Kind=solar::roomKindAt(Group,I,Editor.furniture);
            if(Kind<0) return;
            if((Editor.furniture?int(Plan.apps.size())-Plan.installed:Plan.installed)>=
               (Editor.furniture?solar::furnitureCapacity:solar::roomCapacity))
            {
                Message(TEXT("Alle Plätze in dieser Kategorie sind belegt."));
                return;
            }
            // In the cutaway the visible plus adds directly on this floor.
            // The row still starts the existing drag onto the floor plan.
            if(Editor.preview && X>=hp::object(I,Editor.furniture).x+338.f)
            {
                const bool Added=ChangeHouse([&]()
                {
                    Editor.addApp(Kind,FloorId,X,Y);
                    return Editor.drop(B);
                },TEXT("Kein Platz. Türen, Treppe und andere Objekte freihalten."));
                PlacementFeedback(Added);
                return;
            }
            Editor.addApp(Kind,FloorId,X,Y);
            if(Editor.preview) { Editor.preview=false; RefreshHouseModel(); }
            return;
        }
}
if(Editor.preview)
{
    if(Click && Editor.hit.index>=0)
    {
        SiteEdit.page=Editor.hit.page;
        Editor.selected=Editor.hit.index;
        Editor.preview=Editor.drawing=false;
        Editor.hit={};
        Editor.view={};
        NoticeTime=0.f;
        RefreshHouseModel();
    }
    return;
}
if(Tapped(hp::grid)) { Editor.showGrid=!Editor.showGrid; return; }
if(Tapped(hp::dimensions)) { Editor.dimensions=!Editor.dimensions; return; }
const solar::FloorDrawing CanvasMap(Plan,Editor.view);
if(Rooms && Click && !Editor.drawing)
{
    const solar::Anchor Spot=B.outletAnchor();
    const bool Marker=Spot.face==FloorId && CanvasMap.inside(CanvasMap.px(Spot.v),CanvasMap.py(Spot.u)) &&
        std::hypot(X-CanvasMap.px(Spot.v),Y-CanvasMap.py(Spot.u))<=15.;
    if(Marker || (Editor.selected<0 && Tapped(hp::outletHouse)))
    {
        Editor.outlet.begin(B);
        NoticeTime=0.f;
        return;
    }
}
if(Tapped(hp::fit) || Tapped(hp::overview)) { Editor.view={}; return; }
if(Stepped(hp::minus) || Stepped(hp::plus))
{
    CanvasMap.magnify(Editor.view,Stepped(hp::minus)?-1:1);
    return;
}
if(Click && Editor.dimensions && Editor.selected>=0 && !Editor.drawing)
{
    const solar::FloorMarker Guides(CanvasMap,Rooms?&Plan.walls[Editor.selected]:nullptr,
                                   Rooms?nullptr:&Plan.apps[Editor.selected]);
    const int Field=Tapped(Guides.horizontal)?2:Tapped(Guides.vertical)?1:Rooms && Tapped(Guides.length)?0:-1;
    if(Guides.shown && Field>=0)
    {
        Editor.startNumber(Field,Rooms,Plan);
        NoticeTime=0.f;
        return;
    }
}
if(Click && CanvasMap.inside(X,Y))
{
    Editor.start(B,Rooms,FloorId,X,Y);
    NoticeTime=0.f;
    return;
}
if(!Rooms && Tapped(hp::snapApps)) { Editor.snap=!Editor.snap; return; }
const int Direction=Press(EKeys::Tab)?1:Change(hp::pick);
const int Total=Rooms?int(Plan.walls.size()):int(Plan.apps.size());
if(Direction)
{
    for(int I=1;I<=Total;++I)
    {
        const int K=Cycle(Editor.selected<0 && Direction<0?0:Editor.selected,Direction*I,Total);
        if((Rooms?Plan.walls[K].floor:Plan.apps[K].floor)==FloorId)
        {
            Editor.selected=K;
            Editor.drawing=false;
            Editor.reveal(Plan,SiteEdit.page);
            break;
        }
    }
    return;
}
const int Index=Editor.selected;
if(Rooms && Index<0)
{
    for(int I=0;I<2;++I) if(Tapped(hp::input(I)))
    {
        Editor.drawing=false;
        Editor.startNumber(I,true,Plan);
        NoticeTime=0.f;
        return;
    }
    const bool Match=Tapped(hp::matchShell),Standard=Tapped(hp::standardSize);
    const int WidthStep=Change(hp::prop(0)),DepthStep=Change(hp::prop(1));
    if(!Match && !Standard && !WidthStep && !DepthStep) return;
    const int StepCm=Precise || !Editor.snap?1:10;
    const int TargetWidth=Match?Plan.shellWidth(B):Standard?Plan.standardWidth:
        std::clamp(Plan.roomWidth+WidthStep*StepCm,600,1800);
    const int TargetDepth=Match?Plan.shellDepth(B):Standard?Plan.standardDepth:
        std::clamp(Plan.roomDepth+DepthStep*StepCm,550,2400);
    if(TargetWidth==Plan.roomWidth && TargetDepth==Plan.roomDepth && (!Match || B.roomsFollowHouse()))
    {
        if(WidthStep || DepthStep)
            Message(WidthStep?TEXT("Innenbreite von 6,00 bis 18,00 m möglich."):
                TEXT("Innentiefe von 5,50 bis 24,00 m möglich."));
        return;
    }
    if(!Plan.allowed(TargetWidth,TargetDepth))
    {
        Message(!Plan.allowed(TargetWidth,Plan.roomDepth)?TEXT("Innenbreite von 6,00 bis 18,00 m möglich."):
            TEXT("Innentiefe von 5,50 bis 24,00 m möglich."));
        return;
    }
    ChangeHouse([&]()
    {
        if(!(Match?Plan.matchShell(B):Plan.resize(B,TargetWidth,TargetDepth))) return false;
        B.independentRooms=!Match;
        Editor.drawing=false;
        return true;
    },TEXT("Zu eng für Durchgänge und Möbel. Mehr Platz lassen."));
    return;
}
if(Index<0 || Index>=Total) return;
for(int I=0;I<4;++I)
{
    if(!Tapped(hp::input(I))) continue;
    if(I==1 || I==2 || (I==0 && (Rooms || !Plan.apps[Index].furniture())) ||
       (I==3 && Rooms && Plan.walls[Index].door>0.))
    {
        Editor.startNumber(I,Rooms,Plan);
        NoticeTime=0.f;
        return;
    }
}
if(Tapped(hp::remove) || Press(EKeys::Delete))
{
    ChangeHouse([&]()
    {
        if(!(Rooms?Plan.removeWall(Index):Plan.remove(Index))) return false;
        Editor.selected=-1;
        return true;
    },TEXT("Dieses Grundgerät lässt sich nur verschieben."));
    return;
}
const bool Rotate=Tapped(hp::turn) || Press(EKeys::R);
const int Amount=Change(hp::prop(0));
const double Increment=Precise || !Editor.snap?1.:10.;
const double Along=(Change(hp::prop(1))-Vertical)*Increment;
const double Across=(Change(hp::prop(2))+By)*Increment;
const int Secondary=Change(hp::prop(3));
if(Rooms)
{
    auto Wall=Plan.walls[Index];
    if(Tapped(hp::transfer))
    {
        if(Wall.length<120.) { Message(TEXT("Eine Tür braucht mindestens 1,20 m Wand.")); return; }
        if(Wall.door>0.) Wall.door=0.;
        else
        {
            // Keep the doorway centred where possible. If a cabinet or a
            // joining wall blocks it, try the next clear position on this wall.
            ChangeHouse([&]()
            {
                for(double Offset=0.;Offset<=Wall.length*.5-60.+Increment;Offset+=Increment)
                    for(int Side:{1,-1})
                    {
                        if(Side<0 && Offset==0.) continue;
                        Wall.door=std::clamp(Wall.length*.5+Side*Offset,60.,Wall.length-60.);
                        if(Plan.setWall(B,Index,Wall)) return true;
                    }
                return false;
            },TEXT("Hier ist kein Platz für einen 90 cm breiten Durchgang."));
            return;
        }
    }
    else if(Rotate) Wall.alongX=!Wall.alongX;
    else if(Amount)
    {
        Wall.length+=Amount*Increment;
        if(Wall.door>0. && Wall.length>=120.) Wall.door=std::min(Wall.door,Wall.length-60.);
    }
    else if(Secondary && Wall.door>0.)
        Wall.door=std::clamp(Wall.door+Secondary*Increment,60.,Wall.length-60.);
    else if(Along || Across) { Wall.x+=Along; Wall.y+=Across; }
    if(Wall==Plan.walls[Index]) return;
    ChangeHouse([&](){ return Plan.setWall(B,Index,Wall); },TEXT("Zu wenig Platz für die Wand oder den Durchgang."));
    return;
}
auto Appliance=Plan.apps[Index];
if(Tapped(hp::transfer))
{
    if(!B.has(OtherFloor)) { Message(TEXT("Dieses Zuhause hat nur eine Wohnetage.")); return; }
    Appliance.floor=OtherFloor;
    auto Trial=Plan;
    if(!Trial.put(B,Index,Appliance) && !solar::apartment::nearestSpace(B,Plan,Appliance,Index))
    {
        Message(TEXT("Kein freier Platz auf der anderen Etage."));
        return;
    }
}
else if(Rotate || (Appliance.furniture() && Secondary))
{
    Appliance.turn=Cycle(Appliance.turn,Rotate?1:Secondary,4);
    Editor.fitTurn(B,Index,Appliance);
}
else if(Amount && !Appliance.furniture())
    Appliance.watts=std::clamp(Appliance.watts+Amount*(Precise?1:10),1,solar::maxDeviceWatts);
else if(Secondary && !Appliance.furniture()) Appliance.mode=Cycle(Appliance.mode+1,Secondary,3)-1;
else if(Along || Across) { Appliance.x+=Along; Appliance.y+=Across; }
if(Appliance==Plan.apps[Index]) return;
ChangeHouse([&]()
{
    if(!Plan.put(B,Index,Appliance)) return false;
    SiteEdit.floor=int(Appliance.floor==solar::Face::OG);
    return true;
},TEXT("Kein Platz. Türen, Treppe und andere Objekte freihalten."));
