// One floor and the same rotated footprints for editing, operation and
// comparisons. The caller supplies the viewport, grid and selection.
const auto Outline=Snow;
const auto WallColour=Technical?Soft:rgb(solar::interior::wallTones[Plan.wallStyle[Storey]]);
auto PlanBox=[&](float U,float V,float W,float H,const auto& InkColour)
{
    if(solar::FloorDrawing::crop(U,V,W,H,PlanMap.L,PlanMap.T,PlanMap.R,PlanMap.D)) Round(U,V,W,H,0.f,InkColour);
};
auto PlanRound=[&](float U,float V,float W,float H,float Radius,const auto& InkColour)
{
    if(solar::FloorDrawing::crop(U,V,W,H,PlanMap.L,PlanMap.T,PlanMap.R,PlanMap.D)) Round(U,V,W,H,std::min(Radius,.5f*std::min(W,H)),InkColour);
};
auto PlanLine=[&](float U,float V,float EndU,float EndV,float Pen,const auto& InkColour)
{
    if(solar::FloorDrawing::clip(U,V,EndU,EndV,PlanMap.L,PlanMap.T,PlanMap.R,PlanMap.D)) Line(U,V,EndU,EndV,Pen,InkColour);
};
PlanBox(L-6,T-6,R-L+12,D-T+12,WallColour);
PlanBox(L-2,T-2,R-L+4,D-T+4,Outline);
if(Technical) PlanBox(L,T,R-L,D-T,Panel);
else
{
    const int GroundColour=solar::interior::floorTones[Plan.floorStyle[Storey]];
    PlanBox(L,T,R-L,D-T,rgb(GroundColour));
    // A pale wash keeps the chosen floor tone readable under dark lines and labels.
    auto WashFloor=Chalk;
    WashFloor.A=.45f;
    PlanBox(L,T,R-L,D-T,WashFloor);
}
auto DrawStructure=[&]()
{
    if(solar::twoStoreys(B))
    {
        const auto Stairs=solar::apartment::stairs(Plan);
        const float U=PlanMap.px(Stairs.lo),V=PlanMap.py(Stairs.right);
        const float W=PlanMap.px(Stairs.hi)-U,H=PlanMap.py(Stairs.left)-V;
        PlanBox(U,V,W,H,Outline);
        for(int I=0;I<11;++I) PlanBox(U+2,V+2+I*(H-3)/11.f,W-4,(H-3)/11.f-1.6f,Soft);
        const float Middle=U+W*.5f;
        PlanLine(Middle,V+.8f*H,Middle,V+.2f*H,1.8f,Chalk);
        for(int I:{-1,1}) PlanLine(Middle,V+.8f*H,Middle+I*5,V+.8f*H-7,2.f,Chalk);
    }
    const auto& Entry=solar::living[9];
    const float DoorX=PlanMap.px(Entry.lo),DoorY=PlanMap.py(Entry.right),DoorW=PlanMap.px(Entry.hi)-DoorX;
    PlanBox(DoorX,DoorY,DoorW,D-DoorY+6,Outline);
    PlanLine(DoorX,D,DoorX,DoorY,2.f,Mint);
    for(int I=0;I<12;++I)
    {
        const double A=I*7.5*solar::rad,Z=A+7.5*solar::rad;
        PlanLine(DoorX+DoorW*float(std::cos(A)),D-DoorW*float(std::sin(A)),
             DoorX+DoorW*float(std::cos(Z)),D-DoorW*float(std::sin(Z)),1.4f,Soft);
    }
};
auto DrawWall=[&](const solar::Partition& W,int Id,bool Live)
{
    if(W.floor!=FloorId || W.length<=0.) return;
    const bool Chosen=Live || (Rooms && Id==Selection);
    const bool Over=Rooms && Id==UnderMouse;
    const auto Tint=Chosen?(Live?Mark:Mint):Over?Gold:WallColour;
    auto Stroke=[&](double Start,double End)
    {
        if(End<=Start) return;
        const float X1=PlanMap.px(W.alongX?W.y:Start),Y1=PlanMap.py(W.alongX?Start:W.x);
        const float X2=PlanMap.px(W.alongX?W.y:End),Y2=PlanMap.py(W.alongX?End:W.x);
        const float Thickness=float(solar::Partition::width*PlanMap.scale);
        const float U=W.alongX?X1-Thickness*.5f:X1,V=W.alongX?Y2:Y1-Thickness*.5f;
        const float Span=W.alongX?Thickness:X2-X1,Rise=W.alongX?Y1-Y2:Thickness;
        PlanBox(U-1.5f,V-1.5f,Span+3,Rise+3,Outline);
        PlanBox(U,V,Span,Rise,Tint);
    };
    if(W.door>0. && W.door<=W.length)
    {
        const double Centre=W.start()+W.door;
        const double HalfOpening=solar::Partition::opening*.5;
        Stroke(W.start(),Centre-HalfOpening);
        Stroke(Centre+HalfOpening,W.end());
        const float DX=PlanMap.px(W.alongX?W.y:Centre),DY=PlanMap.py(W.alongX?Centre:W.x);
        const float Half=float(HalfOpening*PlanMap.scale);
        if(W.alongX)
        {
            PlanBox(DX-Half,DY-Half,2*Half,2*Half,FLinearColor(Gold.R,Gold.G,Gold.B,.14f));
            PlanLine(DX,DY-Half,DX,DY+Half,1.f,Soft);
            for(int K:{-1,1}) PlanLine(DX-6,DY+K*Half,DX+6,DY+K*Half,3.f,Tint);
        }
        else
        {
            PlanBox(DX-Half,DY-Half,2*Half,2*Half,FLinearColor(Gold.R,Gold.G,Gold.B,.14f));
            PlanLine(DX-Half,DY,DX+Half,DY,1.f,Soft);
            for(int K:{-1,1}) PlanLine(DX+K*Half,DY-6,DX+K*Half,DY+6,3.f,Tint);
        }
        if(Chosen || Over)
        {
            PlanRound(DX-7,DY-7,14,14,7,Outline);
            PlanRound(DX-4,DY-4,8,8,4,Gold);
        }
    }
    else Stroke(W.start(),W.end());
    if(Chosen || Over)
    {
        for(double End:{W.start(),W.end()})
        {
            const float X=PlanMap.px(W.alongX?W.y:End),Y=PlanMap.py(W.alongX?End:W.x);
            PlanRound(X-7,Y-7,14,14,7,Outline);
            PlanRound(X-4,Y-4,8,8,4,Tint);
        }
    }
};
auto DrawApp=[&](const solar::RoomDevice& A,int Id,bool Live,const solar::Furniture* Fixed=nullptr)
{
    if(A.floor!=FloorId) return;
    const bool Chosen=Live || (!Rooms && Id==Selection);
    const bool Over=!Rooms && Id==UnderMouse;
    const auto Material=A.kind==solar::plantKind?rgb(0xa6c68b):
        A.kind>=solar::vanityKind?rgb(0xcfe8e8):A.furniture()?rgb(0xe4c6a0):rgb(0x9fc3d0);
    const auto Tint=Chosen?(Live?Mark:Mint):Over?Gold:Technical?(A.furniture()?Sub:Teal):Material;
    const double HalfX=Fixed?(Fixed->right-Fixed->left)*.5:A.dx();
    const double HalfY=Fixed?(Fixed->hi-Fixed->lo)*.5:A.dy();
    const float X=PlanMap.px(A.y-HalfY),Y=PlanMap.py(A.x+HalfX);
    const float W=PlanMap.px(A.y+HalfY)-X,H=PlanMap.py(A.x-HalfX)-Y;
    if(X+W<PlanMap.L-7 || X>PlanMap.R+7 || Y+H<PlanMap.T-7 || Y>PlanMap.D+7) return;
    const float CX=X+W*.5f,CY=Y+H*.5f;
    const float Radius=Technical?0.f:std::min(5.f,.16f*std::min(W,H));
    PlanRound(X-1,Y-1,W+2,H+2,Radius+1,Chosen?Tint:Outline);
    PlanRound(X+1,Y+1,W-2,H-2,Radius,Tint);
    // Local front, back and sides rotate together with the item.
    auto Point=[&](double Along,double Across)
    {
        const double P1=2.*(A.turn%2?HalfY:HalfX)*Along,P2=2.*(A.turn%2?HalfX:HalfY)*Across;
        const double DX=A.turn==0?P1:A.turn==1?-P2:A.turn==2?-P1:P2;
        const double DY=A.turn==0?P2:A.turn==1?P1:A.turn==2?-P2:-P1;
        return solar::V{PlanMap.px(A.y+DY),PlanMap.py(A.x+DX),0.};
    };
    auto Detail=[&](double U,double V,double U2,double V2,float Pen)
    {
        const auto One=Point(U,V),Two=Point(U2,V2);
        PlanLine(float(One.x),float(One.y),float(Two.x),float(Two.y),Pen,Outline);
    };
    if(Technical || std::min(W,H)<14.f)
    {
        // Front edge stays visible when symbols simplify at small scales.
        Detail(-.32,-.31,-.32,.31,Chosen?2.f:1.f);
        return;
    }
    // All details are relative to the local length and width. A sink,
    // cupboard or chair keeps its front edge through all four rotations.
    auto Inset=[&](double U,double V,double Depth,double Width,float Corner)
    {
        const auto Near=Point(U-Depth*.5,V-Width*.5),Far=Point(U+Depth*.5,V+Width*.5);
        const float Left=float(std::min(Near.x,Far.x)),Top=float(std::min(Near.y,Far.y));
        const float SpanX=float(std::abs(Near.x-Far.x)),SpanY=float(std::abs(Near.y-Far.y));
        const float Curve=std::min(Corner,std::min(SpanX,SpanY)*.5f);
        PlanRound(Left,Top,SpanX,SpanY,Curve,Outline);
        if(SpanX>4 && SpanY>4)
            PlanRound(Left+1.6f,Top+1.6f,SpanX-3.2f,SpanY-3.2f,std::max(.1f,Curve-1.6f),Tint);
    };
    auto DotAt=[&](double U,double V,float Size)
    {
        const auto At=Point(U,V);
        PlanRound(float(At.x)-Size,float(At.y)-Size,2*Size,2*Size,Size,Outline);
    };
    if(A.kind==9 || A.kind==solar::bedKind || A.kind==solar::singleBedKind || A.kind==solar::armchairKind)
    {
        Detail(.29,-.42,.29,.42,2.f);
        for(int I:{-1,1}) Detail(.38,I*.41,-.38,I*.41,2.f);
        if(A.kind==solar::bedKind || A.kind==solar::singleBedKind)
        {
            if(A.kind==solar::bedKind) Detail(.29,0.,.42,0.,2.f);
            Detail(.07,-.41,.07,.41,2.f);
        }
        else if(A.kind==9) for(int I:{-1,1}) Detail(.28,I*.14,-.38,I*.14,1.3f);
        else Inset(-.04,0.,.45,.57,4.f);
    }
    else if(A.kind==solar::diningKind)
    {
        Inset(0.,0.,.86,.44,4.f);
        for(int I:{-1,1}) for(int J:{-1,1})
        {
            Inset(I*.215,J*.345,.28,.20,3.f);
            Detail(I*.215-.11,J*.46,I*.215+.11,J*.46,1.8f);
            DotAt(I*.215,J*.12,3.2f);
        }
    }
    else if(A.kind==solar::sinkKind || A.kind==solar::vanityKind)
    {
        const bool Kitchen=A.kind==solar::sinkKind;
        const double Centre=Kitchen?-.14:0.;
        Inset(0.,Centre,.51,Kitchen?.48:.73,Kitchen?3.f:8.f);
        Detail(.39,Centre,.15,Centre,2.f);
        DotAt(-.05,Centre,1.4f);
        if(Kitchen) for(double V:{.19,.28,.37}) Detail(.23,V,-.23,V,1.3f);
    }
    else if(A.kind==solar::drawerKind || A.kind==solar::dresserKind || A.kind==solar::nightstandKind)
    {
        const bool Split=A.kind==solar::dresserKind;
        if(Split) Detail(-.31,0.,.38,0.,1.4f);
        for(double U:{-.1,.20})
        {
            Detail(U,-.4,U,.4,1.3f);
            if(Split) for(int I:{-1,1}) DotAt(U+.1,I*.22,1.2f);
            else DotAt(U+.10,0.,1.2f);
        }
    }
    else if(A.kind==solar::counterKind || A.kind==solar::islandKind)
    {
        Inset(0.,0.,.72,.87,2.f);
        if(A.kind==solar::islandKind)
        {
            Inset(.05,-.21,.49,.30,3.f);
            for(double U:{-.08,.16}) for(double V:{.16,.30}) DotAt(U,V,3.3f);
        }
    }
    else if(A.kind==solar::diningChairKind)
    {
        Inset(-.05,0.,.54,.70,4.f);
        Detail(.33,-.37,.33,.37,2.6f);
    }
    else if(A.kind==solar::plantKind)
    {
        DotAt(0.,0.,2.8f);
        for(int I=0;I<6;++I)
        {
            const double Angle=I*60.*solar::rad;
            Detail(.15*std::cos(Angle),.15*std::sin(Angle),.31*std::cos(Angle),.31*std::sin(Angle),2.6f);
        }
    }
    else if(A.kind==solar::rugTableKind) Inset(0.,0.,.70,.82,8.f);
    else if(A.kind==solar::consoleKind || A.kind==solar::sideboardKind)
    {
        if(A.kind==solar::consoleKind) Detail(.18,-.34,.18,.34,3.f);
        for(int I:{-1,1}) Detail(-.32,I*.18,A.kind==solar::consoleKind?.16:.37,I*.18,1.5f);
    }
    else if(A.kind==solar::coatKind)
    {
        Detail(.27,-.38,.27,.38,2.f);
        for(double V:{-.28,0.,.28}) { Detail(.22,V,-.11,V,1.8f); DotAt(-.11,V,2.f); }
    }
    else if(A.kind==solar::showerKind)
    {
        for(int I:{-1,1}) for(int J:{-1,1}) Detail(I*.34,J*.34,I*.08,J*.08,1.1f);
        DotAt(0.,0.,2.8f);
        Detail(.40,-.40,.40,.4,2.f);
    }
    else if(A.kind==solar::bathKind)
    {
        Inset(0.,0.,.73,.87,12.f);
        DotAt(0.,.30,1.8f);
        Detail(0.,.44,0.,.35,2.4f);
    }
    else if(A.kind==solar::wcKind)
    {
        Inset(-.09,0.,.58,.65,7.f);
        Inset(.31,0.,.20,.76,1.5f);
    }
    else if(A.kind==4 || A.kind==7)
    {
        const float Dot=std::min(W,H)*.27f;
        PlanRound(CX-Dot,CY-Dot,2*Dot,2*Dot,Dot,Outline);
        PlanRound(CX-2,CY-2,4,4,2,Tint);
    }
    else if(A.kind==5)
        for(int I:{-1,1}) for(int J:{-1,1}) PlanRound(CX+I*W*.19f-3,CY+J*H*.19f-3,6,6,3,Outline);
    else if(A.kind==solar::wardrobeKind || A.kind==10)
        for(int I:{-1,0,1}) Detail(.4,.22*I,-.4,.22*I,1.5f);
    else if(A.kind==1 || A.kind==6) Detail(.15,-.36,.15,.36,4.f);
    else Detail(.16,-.37,.16,.37,1.4f);
    Detail(-.35,-.24,-.35,.24,2.4f);
    if(Chosen)
    {
        const auto FrontEdge=Point(-.44,0.);
        PlanRound(float(FrontEdge.x)-4,float(FrontEdge.y)-4,8,8,4,Outline);
        PlanRound(float(FrontEdge.x)-2,float(FrontEdge.y)-2,4,4,2,Gold);
    }
};
