// A single orthographic site drawing. Keep the world transform independent
// of the HUD anchors, including the gutters of tall and ultrawide displays.
void ASolarHUD::ArrayMap(const solar::Build& B,bool Technical,float X,float Y,float W,float H,
                         float Zoom,float PanX,float PanY,float Interior,float FocusX,float FocusY)
{
    using namespace solarui;
    const float DockSize=solarfront::dockPlan.scale;
    TGuardValue<solarfront::DockPlan> FlatCanvas(solarfront::dockPlan,solarfront::DockPlan{});
    const bool Small=W<1350.f,Indoor=Interior>0.f;
    const float L=X,T=Y,R=X+W,D=Y+H;
    const auto Shell=B.house();
    const double Front=B.park()?B.panelBounds(B.site).lo:B.gardenEdge();
    const double Back=B.park()?B.panelBounds(B.site).hi:Shell.right;
    const double Span=B.park()?2.*B.panelBounds(B.site).side:2.*B.fenceSide();
    const float Wide=W-(Small?0.f:390.f*DockSize);
    const float Tall=H-(Small?0.f:315.f*DockSize);
    const float Scale=Indoor?Interior:Zoom*float(std::min(Wide/std::max(Span+180.,Small?3080.:3950.),
        Tall/std::max(400.,Back-Front+(Small?100.:340.))));
    const double Centre=Indoor?.5*(Shell.front+Shell.back):.5*(Front+Back);
    const float U0=Indoor?FocusX:(L+R)*.5f+(Small?0.f:190.f*DockSize)+PanX;
    const float V0=Indoor?FocusY:(T+D)*.5f-(Small?0.f:11.f*DockSize)+PanY;
    auto Px=[&](double Across){ return U0+float(Across*Scale); };
    auto Py=[&](double Along){ return V0-float((Along-Centre)*Scale); };
    auto Blend=[](FLinearColor A,FLinearColor C,float Weight)
    {
        auto Mix=A+(C-A)*Weight; Mix.A=1.f; return Mix;
    };
    const auto Paper=Blend(Panel,Chalk,.32f);
    const auto Outline=Blend(Snow,Soft,Technical?.12f:.55f);
    // Material swatches are shared with the floor plan and exterior editor.
    const auto Timber=rgb(solar::interior::floorTones[0]);
    const auto Foliage=rgb(solar::exterior::frames[4]);
    const auto Grass=Technical?Paper:Blend(rgb(solar::interior::wallTones[3]),Chalk,.31f);
    const auto GrassLight=Blend(Grass,Chalk,Technical?.12f:.23f);
    const auto Wood=Technical?Soft:rgb(solar::exterior::boards[0]);
    const auto Clay=Technical?Blend(Soft,Paper,.86f):Blend(rgb(solar::interior::wallTones[5]),Timber,.3f);
    const auto Leaf=Technical?Blend(Soft,Paper,.76f):Blend(Foliage,Grass,.24f);
    const auto LeafLight=Technical?Paper:Blend(Leaf,GrassLight,.45f);
    const auto Road=Blend(Soft,Paper,Technical?.85f:.47f);
    const auto Paving=Technical?Blend(Paper,Soft,.06f):Blend(rgb(solar::interior::floorTones[3]),Chalk,.33f);

    // Batch the solids, lines and tree canopies. Clip each primitive to its
    // own comparison column, also when a user zooms a panel across an edge.
    TArray<FCanvasUVTri> List;
    List.Reserve(2048);
    auto Pixel=[&](FVector2D P){ return FVector2D(LeftMargin+Unit*P.X,TopMargin+Unit*P.Y); };
    auto Convex=[&](const FVector2D* Vertices,int Count,FLinearColor Colour)
    {
        FVector2D Points[2][40];
        const FVector2D* In=Vertices;
        for(int ClipSide=0;ClipSide<4 && Count>=3;++ClipSide)
        {
            auto* Out=Points[ClipSide%2];
            auto Gap=[&](FVector2D P) { return ClipSide==0?P.X-L:ClipSide==1?R-P.X:ClipSide==2?P.Y-T:D-P.Y; };
            int Used=0;
            for(int J=0;J<Count;++J)
            {
                const auto A=In[J],C=In[(J+1)%Count];
                const double Start=Gap(A),End=Gap(C);
                if(Start>=0.) Out[Used++]=A;
                if((Start>=0.)!=(End>=0.)) Out[Used++]=A+(C-A)*(Start/(Start-End));
            }
            In=Out;
            Count=Used;
        }
        for(int I=2;I<Count;++I)
            AddTriangle(List,Pixel(In[0]),Pixel(In[I-1]),Pixel(In[I]),Colour,Colour,Colour);
    };
    auto Fill=[&](float U,float V,float SizeX,float SizeY,FLinearColor Tone)
    {
        if(!solar::FloorDrawing::crop(U,V,SizeX,SizeY,L,T,R,D)) return;
        const auto A=Pixel({U,V}),C=Pixel({U+SizeX,V+SizeY});
        AddTriangle(List,A,FVector2D(C.X,A.Y),C,Tone,Tone,Tone);
        AddTriangle(List,A,C,FVector2D(A.X,C.Y),Tone,Tone,Tone);
    };
    auto Stroke=[&](float A,float C,float E,float F,float Thick,FLinearColor Tone)
    {
        if(A==E) { Fill(A-Thick*.5f,std::min(C,F),Thick,std::abs(C-F),Tone); return; }
        if(C==F) { Fill(std::min(A,E),C-Thick*.5f,std::abs(A-E),Thick,Tone); return; }
        const FVector2D Start(A,C),End(E,F);
        const auto Perp=FVector2D(C-F,E-A).GetSafeNormal()*(.5*Thick);
        const FVector2D Quad[]={Start+Perp,End+Perp,End-Perp,Start-Perp};
        Convex(Quad,4,Tone);
    };
    auto Disc=[&](float U,float V,float Radius,FLinearColor Tone)
    {
        if(U+Radius<L || U-Radius>R || V+Radius<T || V-Radius>D) return;
        FVector2D Ring[32];
        const int Steps=Radius<9?12:Radius<24?20:32;
        for(int I=0;I<Steps;++I)
        {
            const double Angle=2.*PI*I/Steps;
            Ring[I]=FVector2D(U+Radius*std::cos(Angle),V+Radius*std::sin(Angle));
        }
        Convex(Ring,Steps,Tone);
    };
    Fill(L,T,W,H,Grass);
    if(!(Scale>0.f)) { Translucent(Canvas,MoveTemp(List)); return; }
#include "SolarSiteContext.inl"
    if(!B.park()) Context(false);
    const float Pen=Small?1.f:1.6f;
    const float Eave=Px(-Shell.halfWidth),EndEave=Px(Shell.halfWidth);
    const float Far=Py(Shell.right),Near=Py(Shell.left);
    auto Roof=[&](float Offset,bool Own)
    {
        const float A=Eave+Offset,C=EndEave+Offset;
        const auto Surface=Technical?Paper:Own?Blend(Timber,Chalk,.28f):Clay;
        Fill(A-Pen,Far-Pen,C-A+2*Pen,Near-Far+2*Pen,Outline);
        Fill(A,Far,C-A,Near-Far,Surface);
        const float Ridge=Py(Shell.ridge());
        if(Shell.slope>0.)
        {
            if(!Technical)
            {
                Fill(A,Far,C-A,Ridge-Far,Blend(Surface,Wood,.24f));
                const auto Rows=Blend(Surface,Outline,.16f);
                for(float V=Far+46*Scale;V<Near;V+=46*Scale) Fill(A,V,C-A,.75f,Rows);
            }
            else
            {
                const float Pitch=std::max(9.f,Scale*37.f);
                auto Joint=Wood; Joint.A=.29f;
                int Band=0;
                for(float V=Far;V<Near;V+=Pitch,++Band)
                {
                    Fill(A,V,C-A,.85f,Joint);
                    for(float U=A+Pitch*(1+(Band%2));U<C;U+=Pitch*2)
                        Fill(U,V,.85f,std::min(Pitch,Near-V),Joint);
                }
            }
            Stroke(A,Ridge,C,Ridge,Pen,Technical?Outline:Wood);
        }
        else
        {
            const float Lip=std::max(2.f,Scale*14);
            Fill(A+Lip,Far+Lip,C-A-2*Lip,Near-Far-2*Lip,Outline);
            Fill(A+Lip+1,Far+Lip+1,C-A-2*Lip-2,Near-Far-2*Lip-2,Technical?Paper:Paving);
        }
    };
    if(!B.park())
    {
        const float A=Px(-B.fenceSide()),C=Px(B.fenceSide());
        const float Start=Py(B.fence()?345.:B.gardenEdge()+32.);
        const float End=Py(B.fence()?Shell.back+38.:std::max(1521.,Shell.back+38.));
        Fill(A,End,C-A,Start-End,GrassLight);
        const float Porch=Py(Shell.front);
        const float Path=std::min(Start,Porch+Scale*390.f);
        Fill(Eave,Porch,EndEave-Eave,Path-Porch,Paving);
        if(Technical || Scale>.12f)
        {
            const auto Seam=Blend(Paving,Soft,.2f);
            for(float V=Porch+74*Scale;V<Path;V+=74*Scale) Fill(Eave,V,EndEave-Eave,.7f,Seam);
            for(float U=Eave+74*Scale;U<EndEave;U+=74*Scale) Fill(U,Porch,.7f,Path-Porch,Seam);
        }
        Fill(Px(-62.),Path,124*Scale,Start-Path,Paving);
        if(!B.emptyLot)
        {
            const float Beam=Technical?Pen:std::max(Pen,12.f*Scale);
            for(float U:{A,C}) Stroke(U,End,U,Start,Beam,Wood);
            Stroke(A,End,C,End,Beam,Wood);
            if(B.fence()) Stroke(A,Start,C,Start,Beam,Wood);
        }
        if(B.homeStyle==2) Roof(float(B.twinY()*Scale),false);
        Context(true);
        if(!Indoor) Roof(0.f,true);
    }
    if(Technical)
    {
        const float M=Scale*100.f;
        auto Grid=[&](int I){ auto Colour=Outline; Colour.A=I%5?.105f:.28f; return Colour; };
        for(int I=int(std::floor((L-U0)/M));U0+I*M<R;++I) Fill(U0+I*M,T,I%5?.78f:1.2f,H,Grid(I));
        const float Zero=Py(Shell.left);
        for(int I=int(std::floor((T-Zero)/M));Zero+I*M<D;++I) Fill(L,Zero+I*M,W,I%5?.78f:1.2f,Grid(I));
    }
    if(Indoor) { Translucent(Canvas,MoveTemp(List)); return; }
    auto Object=[&](double U,double V,double HalfU,double HalfV,bool Window,bool Reserved=false)
    {
        const float A=Px(V-HalfV),C=Py(U+HalfU);
        const float Across=2.f*float(HalfV)*Scale,Along=2.f*float(HalfU)*Scale;
        if(Reserved)
        {
            auto Mask=Warn; Mask.A=.24f;
            Fill(A,C,Across,Along,Mask);
            for(float Q=0;Q<Across+Along;Q+=7.f)
            {
                const float From=std::max(0.f,Q-Along),To=std::min(Across,Q);
                Stroke(A+From,C+Q-From,A+To,C+Q-To,1.f,Warn);
            }
            return;
        }
        Fill(A,C,Across,Along,Window?Foliage:Wood);
        if(Window)
        {
            Fill(A+Across*.5f-.5f,C,1,Along,Chalk);
            Fill(A,C+Along*.5f-.5f,Across,1,Chalk);
        }
        else Fill(A+.23f*Across,C+.23f*Along,.54f*Across,.54f*Along,Chalk);
    };
    if(!B.emptyLot && !B.large())
    {
        if(B.tile()) Object(494.,524.,51.,52.,false);
        if(B.site==solar::Site::Flat) { Object(926.,237.,47.,53.,false); Object(860.,-284.,108.,79.,true); }
    }
    for(int I=0;I<B.items;++I)
    {
        const auto& Part=B.decor[I];
        if(Part.rooftop() && Part.at.face==solar::Face::Roof)
            Object(Part.at.u,Part.at.v,B.depthOf(Part),Part.width(),Part.item==solar::Item::Skylight);
    }
    for(int I=0;I<B.zones;++I)
    {
        const auto& Patch=B.zone[I];
        if(Patch.at.face==solar::Face::Roof || Patch.at.face==solar::Face::Ground)
            Object(Patch.at.u,Patch.at.v,Patch.halfU,Patch.halfV,false,true);
    }
    struct NumberAt { float u,v,size; int n; };
    TArray<NumberAt> Numbers;
    float PvLeft=0,PvRight=0,PvTop=0,PvBottom=0;
    auto ModulesAt=[&](const solar::Build& Data,int BaseIndex)
    {
        for(int I=0;I<Data.count;++I)
        {
            const auto At=Data.center(I),Axis=Data.upAxis(I),Side=Data.sideAxis(I);
            const FVector2D Mid(Px(At.y),Py(At.x));
            auto Up=FVector2D(Axis.y,-Axis.x)*(.5*Scale*Data.panelHeight(I));
            const auto Across=FVector2D(Side.y,-Side.x)*(.5*Scale*Data.panelWidth(I));
            if(Technical && BaseIndex==0)
            {
                const float HW=float(std::abs(Up.X)+std::abs(Across.X)),HH=float(std::abs(Up.Y)+std::abs(Across.Y));
                const float U=float(Mid.X),V=float(Mid.Y);
                PvLeft=I?std::min(PvLeft,U-HW):U-HW; PvRight=I?std::max(PvRight,U+HW):U+HW;
                PvTop=I?std::min(PvTop,V-HH):V-HH; PvBottom=I?std::max(PvBottom,V+HH):V+HH;
            }
            if(Up.Size()<3.) Up=FVector2D(-Across.Y,Across.X).GetSafeNormal()*3.;
            const double Half=std::min(Up.Size(),Across.Size());
            auto Pane=[&](double Factor,FLinearColor Tone)
            {
                const auto DX=Across*Factor,DY=Up*Factor;
                const FVector2D Points[]={Mid-DX-DY,Mid+DX-DY,Mid+DX+DY,Mid-DX+DY};
                Convex(Points,4,Tone);
            };
            Pane(1.,Technical?Mint:Snow);
            if(Half>1.5) Pane(1.-1./Half,Technical?Snow:Blend(Foliage,Snow,.55f));
            const float Font=std::min(17.f,float(Half*1.14));
            if(Font>=7.f && Mid.X-Font>=L && Mid.X+Font<=R && Mid.Y-Font>=T && Mid.Y+Font<=D)
                Numbers.Add(NumberAt{float(Mid.X),float(Mid.Y),Font,BaseIndex+I+1});
        }
    };
    ModulesAt(B,0);
    if(B.balconyUnit>=0 && B.balconyPanels>0) ModulesAt(B.balconySystem(),B.count);
    if(!B.park())
    {
        const auto Socket=B.homeOutlet(),Device=B.unitPos();
        const float U=Px(Device.y),V=Py(Device.x),Case=std::max(4.f,Scale*26.f);
        Fill(U-Case,V-Case*.65f,Case*2,Case*1.3f,Outline);
        Fill(U-Case+1,V-Case*.65f+1,Case*2-2,Case*1.3f-2,Chalk);
        Disc(Px(Socket.y),Py(Socket.x),Small?3.f:5.f,Mint);
    }
#include "SolarSiteDimensions.inl"
}
