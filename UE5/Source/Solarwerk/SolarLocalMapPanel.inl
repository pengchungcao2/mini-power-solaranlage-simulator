// German sub-grid in the same frame and colour roles as the overview.
// Native cells are square metres in projection, not fractions of a degree.
{
    const auto& Data=detailFor(Coords.col,Coords.row);
    const auto& Grid=Data.grid;
    const LocalFrame Plot(Grid);
    const float X0=Plot.x,Y0=Plot.y,Step=Plot.step;
    const float W=Step*Grid.width,H=Step*Grid.height;
    Round(Chart.x,Chart.y,Chart.w,Chart.h,10,Sub);
    Typeface(78,123,TEXT("Deutschland · 1 km"),21,Mint,243,false,1);
    DrawFace(333,127,FString::Printf(TEXT("%d°–%d° N    ·    %d°–%d° E"),Grid.south,Grid.south+1,Grid.west,Grid.west+1),
        17,Snow,391,false,1);
    // Compress adjacent coverage into strips, keeping holes unselectable.
    for(int R=0;R<Grid.height;++R)
    {
        for(int C=0;C<Grid.width;)
        {
            if(Grid.at(C,R)<0) { ++C; continue; }
            int Last=C+1;
            while(Last<Grid.width && Grid.at(Last,R)>=0) ++Last;
            Box(X0+Step*C,Y0+Step*R,Step*(Last-C),Step+.1f,Teal);
            C=Last;
        }
    }
    const auto Lines=FLinearColor(Soft.R,Soft.G,Soft.B,.22f);
    const auto Tens=FLinearColor(Soft.R,Soft.G,Soft.B,.55f);
    for(int C=0;C<=Grid.width;++C)
        Box(X0+Step*C,Y0,C%10?.6f:1.1f,H,C%10?Lines:Tens);
    for(int R=0;R<=Grid.height;++R)
        Box(X0,Y0+Step*R,W,R%10?.6f:1.1f,R%10?Lines:Tens);
    const int Mark=Grid.contains(Point.cell)?Point.cell:-1;
    const int Over=Plot.hit(HotX,HotY);
    const int Focus=Over>=0?Over:Mark;
    // Keep annotations sparse. Labels let the pointer pass through to
    // the actual weather cell. The live crosshair is always on top.
    float PX[8]{},PY[8]{};
    int N=0;
    const char* NearTown=nullptr;
    double Fewest=1.e10;
    for(const auto& Town:Data.places)
    {
        const float LX=Plot.cx(Town.cell),LY=Plot.cy(Town.cell);
        if(Focus>=0)
        {
            const double DX=Plot.column(Focus)-Plot.column(Town.cell),DY=Plot.row(Focus)-Plot.row(Town.cell);
            if(DX*DX+DY*DY<Fewest) { Fewest=DX*DX+DY*DY; NearTown=Town.text; }
        }
        if(N>=8) continue;
        bool Free=true;
        for(int J=0;J<N;++J)
            if(std::abs(PX[J]-LX)<151 && std::abs(PY[J]-LY)<30) Free=false;
        if(!Free) continue;
        PX[N]=LX; PY[N]=LY; ++N;
        Round(LX-3,LY-3,6,6,3,Snow);
        const FString Name(UTF8_TO_TCHAR(Town.text));
        const float NameWidth=FMath::Clamp(12.f+Name.Len()*8.f,45.f,133.f);
        const float NameX=LX+NameWidth+15<Chart.x+Chart.w?LX+6:LX-6-NameWidth;
        Round(NameX,LY-11,NameWidth,22,5,Ink);
        DrawFace(NameX+4,LY-9,Name,15,Snow,NameWidth-8,false,1);
    }
    if(Mark>=0)
    {
        const float MX=Plot.cx(Mark),MY=Plot.cy(Mark);
        Box(X0,MY-.6f,W,1.2f,Mint);
        Box(MX-.6f,Y0,1.2f,H,Mint);
        Round(MX-7,MY-7,14,14,7,Ink);
        Round(MX-5,MY-5,10,10,5,Mint);
    }
    if(Over>=0)
    {
        const float Radius=std::max(3.f,Step*.5f);
        Box(Plot.cx(Over)-Radius,Plot.cy(Over)-Radius,2*Radius,2*Radius,Gold);
    }
    double Lat=0.,Lon=0.;
    if(Grid.position(Focus,Lat,Lon))
    {
        Label(78,708,Num(Lat,5)+TEXT("° N   ")+Num(Lon,5)+TEXT("° E"),17,Snow,292);
        if(NearTown)
            DrawFace(378,708,FString(UTF8_TO_TCHAR(NearTown))+TEXT("  ·  ")+Num(std::sqrt(Fewest),1)+TEXT(" km"),
                     17,Soft,349,false,1);
    }
    else Label(78,708,TEXT("Ort im Raster anklicken oder Pfeiltasten verwenden."),17,Soft,636);
}
