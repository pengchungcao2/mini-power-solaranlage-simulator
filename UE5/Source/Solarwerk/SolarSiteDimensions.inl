// Dimension the orthographic projection. Keep the true panel footprint
// separate from the visible minimum stroke on an edge-on panel.
struct SiteLabel { float x,y,w,h; FString value; FLinearColor ink; };
TArray<SiteLabel> Marks;
auto Note=[&](float U,float V,float Width,float Height,FString Value,FLinearColor Tone)
{
    if(U-Width*.5f<L+1 || U+Width*.5f>R-1 || V-Height*.5f<T+1 || V+Height*.5f>D-1) return;
    Fill(U-Width*.5f,V-Height*.5f,Width,Height,Chalk);
    Marks.Add(SiteLabel{U,V,Width,Height,MoveTemp(Value),Tone});
};
if(Technical)
{
    const float TextH=Small?16.f:21.f,Tick=Small?3.f:4.f;
    auto SiteMeasure=[&](float Start,float End,float Base,float Offset,bool Vertical,double Metres,FLinearColor Tone)
    {
        if(End-Start<7.f || Metres<.01) return;
        const float Bar=Base+Offset,Extra=Offset<0?-4.f:4.f;
        const float Space=TextH*(Metres>=100.?4.f:3.55f);
        const float LabelPos=(Start+End)*.5f;
        const float TagEdge=End-Start<Space+6.f?End+Space*.5f+6.f:LabelPos;
        if(Vertical)
        {
            if(Start<T+3 || End>D-3 || Bar<L+4 || Bar>R-4) return;
            Stroke(Bar,Start-3,Bar,End+3,1,Tone);
            for(float V:{Start,End})
            {
                Stroke(Base,V,Bar+Extra,V,1,Tone);
                Stroke(Bar-Tick,V+Tick,Bar+Tick,V-Tick,1.3f,Tone);
            }
            Note(Bar+(Offset<0?-1.f:1.f)*(4.f+.5f*Space),LabelPos,Space,TextH,Num(Metres,2)+TEXT(" m"),Tone);
        }
        else
        {
            if(Start<L+3 || End>R-3 || Bar<T+3 || Bar>D-3) return;
            Stroke(Start-3,Bar,End+3,Bar,1,Tone);
            for(float U:{Start,End})
            {
                Stroke(U,Base,U,Bar+Extra,1,Tone);
                Stroke(U-Tick,Bar+Tick,U+Tick,Bar-Tick,1.3f,Tone);
            }
            if(TagEdge>End) Stroke(End,Bar,End+8,Bar,1,Tone);
            Note(TagEdge,Bar,Space,TextH,Num(Metres,2)+TEXT(" m"),Tone);
        }
    };
    if(!B.park())
    {
        const bool Below=Far<T+1.6f*TextH && Near+1.6f*TextH<D;
        SiteMeasure(Eave,EndEave,Below?Near:Far,Below?TextH:-TextH,false,Shell.halfWidth*.02,Outline);
        SiteMeasure(Far,Near,EndEave,TextH,true,(Shell.right-Shell.left)*.01,Outline);
    }
    if(!Small && B.count>0)
    {
        SiteMeasure(PvLeft,PvRight,PvBottom,TextH,false,(PvRight-PvLeft)/(100.*Scale),Mint);
        SiteMeasure(PvTop,PvBottom,PvLeft,-TextH,true,(PvBottom-PvTop)/(100.*Scale),Mint);
    }

    // A printed 1:n ratio would be false on an uncalibrated monitor.
    const float Goal=(Small?75.f:135.f)/(100.f*Scale);
    const float Decade=std::pow(10.f,std::floor(std::log10(Goal)));
    const float Metres=Decade*(Goal>=5*Decade?5.f:Goal>=2*Decade?2.f:1.f);
    const float Length=Metres*100*Scale;
    const float U=Small?L+10.f:std::max(470.f,410.f*DockSize),V=Small?D-12.f:603.f;
    const float SpanBox=Small?50.f:65.f;
    Fill(U-6,V-TextH+1,Length+SpanBox+10,TextH+7,Chalk);
    for(int I=0;I<4;++I)
        Fill(U+I*Length*.25f,V-4.f,Length*.25f,5.f,I%2?Soft:Outline);
    for(float A:{U,U+Length}) Stroke(A,V-8,A,V+2,1.3f,Outline);
    Note(U+Length+SpanBox*.5f,V-4,SpanBox,TextH,Num(Metres,Metres<1.f?2:0)+TEXT(" m"),Outline);
    const float CompassX=Small?R-24.f:U+26.f,CompassY=Small?T+24.f:V-66.f;
    const double Az=B.headingDeg*solar::rad;
    const float ArrowX=-float(std::sin(Az)),ArrowY=-float(std::cos(Az));
    const float Radius=Small?12.f:18.f;
    Disc(CompassX,CompassY,Radius+4,Chalk);
    Stroke(CompassX-ArrowX*Radius,CompassY-ArrowY*Radius,CompassX+ArrowX*Radius,CompassY+ArrowY*Radius,2,Outline);
    for(float Sign:{-1.f,1.f})
        Stroke(CompassX+ArrowX*Radius,CompassY+ArrowY*Radius,CompassX+ArrowX*(Radius-8)+Sign*ArrowY*4,
            CompassY+ArrowY*(Radius-8)-Sign*ArrowX*4,2,Mint);
    Note(CompassX,CompassY+Radius+.5f*TextH+3,TextH,TextH,TEXT("N"),Outline);
    if(!Small && B.count>0)
    {
        Note(U+103,V+24,218,21,TEXT("PV 01   ")+Num(B.panelWidth(0)*10.,0)+TEXT(" × ")+
            Num(B.panelHeight(0)*10.,0)+TEXT(" mm   ")+Num(B.panelTilt(0),0)+TEXT("°"),Mint);
    }
}
Translucent(Canvas,MoveTemp(List));
for(const auto& N:Numbers) DrawFace(N.u,N.v-.5f*N.size,FString::FromInt(N.n),N.size,Chalk,N.size*2.f,true,1);
for(const auto& Mark:Marks)
    DrawFace(Mark.x,Mark.y-Mark.h*.38f,Mark.value,Mark.h*.74f,Mark.ink,Mark.w-3.f,true,1);
