// Shared by the editor and both sizes of occupied floor plan. These marks
// never change the projection used by the mouse, the walls or the yard.
const int CadFinish=solar::interior::index(Plan.floorStyle[Storey]);
const bool CadClassic=!Plan.custom && CadFinish==0;
auto CadGrid=Snow,CadMajor=Snow;
CadGrid.A=.24f;
CadMajor.A=.48f;
if(Technical)
{
    // Symbolic hatches, not a cut list. The legacy dining room alone has
    // mineral slabs on a mixed floor (see SolarApartment).
    auto Hatch=[&](float X,float Y,float EndX,float EndY,bool Timber,bool Vertical)
    {
        auto Joint=Snow;
        Joint.A=.11f;
        const float Pitch=Timber?10.f:16.f;
        if(!Timber)
        {
            for(float U=X+Pitch;U<EndX;U+=Pitch) PlanLine(U,Y,U,EndY,1.f,Joint);
            for(float V=Y+Pitch;V<EndY;V+=Pitch) PlanLine(X,V,EndX,V,1.f,Joint);
            return;
        }
        const float Span=Vertical?EndY-Y:EndX-X,Across=Vertical?EndX-X:EndY-Y;
        for(int Row=0;Row*Pitch<Across;++Row)
        {
            const float Start=Row*Pitch,End=std::min(Start+Pitch,Across);
            if(Row)
            {
                if(Vertical) PlanLine(X+Start,Y,X+Start,EndY,1.f,Joint);
                else PlanLine(X,Y+Start,EndX,Y+Start,1.f,Joint);
            }
            for(float At=12.f+(Row%3)*16.f;At<Span;At+=48.f)
            {
                if(Vertical) PlanLine(X+Start,Y+At,X+End,Y+At,1.f,Joint);
                else PlanLine(X+At,Y+Start,X+At,Y+End,1.f,Joint);
            }
        }
    };
    if(CadClassic && FloorId==solar::livingFloor(B))
    {
        const float Split=PlanMap.px(0.),Cross=PlanMap.py(665.);
        Hatch(L,Cross,Split,D,false,false);
        Hatch(L,T,Split,Cross,true,true);
        Hatch(Split,T,R,D,true,true);
    }
    else Hatch(L,T,R,D,CadFinish<3,CadClassic);
}
auto CadScale=[&](float X,float Y,float Available)
{
    // A physical length stays true at every zoom and window size. A fixed
    // 1:N ratio would depend on the unknown display or print dimensions.
    double Cm=1.;
    for(double Choice:{5.,10.,20.,50.,100.,200.,500.,1000.,2000.})
        if(Choice*PlanMap.scale<=Available-47.f) Cm=Choice;
    const float Span=float(Cm*PlanMap.scale);
    Round(X,Y-3,Span,6,0,Snow);
    Round(X+Span*.5f,Y-2,Span*.5f-1,4,0,Panel);
    for(float U:{X,X+Span*.5f,X+Span}) Line(U,Y-5,U,Y+5,1.f,Snow);
    Label(X+Span+6,Y-7,Cm>=100.?Num(.01*Cm,0)+TEXT(" m"):Num(Cm,0)+TEXT(" cm"),14,Snow,41);
};
auto CadExtents=[&](bool Horizontal,bool Vertical,float LeftSpace,float FontSize)
{
    const float MidX=(L+R)*.5f,MidY=(T+D)*.5f;
    auto Readout=[&](float X,float Y,float Width,double Cm)
    {
        Round(X-Width*.5f,Y-FontSize*.5f-2,Width,FontSize+4,3,Panel);
        Label(X,Y-FontSize*.5f,Num(Cm*.01,2)+TEXT(" m"),FontSize,Snow,Width-3,true);
    };
    if(Horizontal)
    {
        const float Y=T-17;
        Line(L-4,Y,R+4,Y,1.f,Snow);
        for(float X:{L,R})
        {
            Line(X,T-5,X,Y-5,1.f,Soft);
            Line(X-3,Y+3,X+3,Y-3,1.6f,Snow);
        }
        Readout(MidX,Y,66.f,Plan.roomWidth);
    }
    if(Vertical)
    {
        const float W=std::min(66.f,LeftSpace-7.f),X=L-6-W*.5f;
        Line(X,T-4,X,D+4,1.f,Snow);
        for(float Y:{T,D})
        {
            Line(X-5,Y,L-5,Y,1.f,Soft);
            Line(X-3,Y+3,X+3,Y-3,1.6f,Snow);
        }
        Readout(X,MidY,W,Plan.roomDepth);
    }
};
