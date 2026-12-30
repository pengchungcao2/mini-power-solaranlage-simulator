// Project from the actual rail coordinates, including variable roof heights.
// The ghost is a translucent overlay, never a second solid ladder.
void ASolarHUD::AccessGuide(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    auto* PC=GetOwningPlayerController();
    if(!PC || PlayerView.Inspect || G.ladderSet) return;
    const bool Pickup=G.step==solar::Step::Guard;
    const double Height=G.cfg.platform();
    const double Y=G.cfg.ladderSide();
    auto Project=[&](FVector Point,FVector2D& Screen)
    {
        return PC->ProjectWorldLocationToScreen(Point,Screen) &&
            FMath::Abs(Screen.X)<Canvas->SizeX*4. && FMath::Abs(Screen.Y)<Canvas->SizeY*4.;
    };
    TArray<FCanvasUVTri> List;
    auto Beam=[&](FVector A,FVector B,double Width,FLinearColor Tone)
    {
        FVector2D P,Q;
        if(!Project(A,P) || !Project(B,Q)) return;
        const auto D=(Q-P).GetSafeNormal();
        const auto N=FVector2D(-D.Y,D.X)*(Width*.5*Unit);
        AddTriangle(List,P-N,P+N,Q-N,Tone,Tone,Tone);
        AddTriangle(List,Q-N,P+N,Q+N,Tone,Tone,Tone);
    };
    if(!Pickup)
    {
        auto At=[&](double Side,double Z){return FVector(-104.+108.*(Z-4.)/(Height+56.),Y+Side*30.,Z);};
        const auto Ghost=rgb(0x71ffdb,G.holdingLadder?.63f:.40f);
        const double Width=G.holdingLadder?10.:6.;
        for(int I=1;I<=G.cfg.rungs()+1;++I)
        {
            const double Low=I==1?4.:Height*(I-1)/G.cfg.rungs();
            const double High=I>G.cfg.rungs()?Height+60.:Height*I/G.cfg.rungs();
            for(double Side:{-1.,1.})
            {
                Beam(At(Side,Low),At(Side,High),Width+4.,Dim);
                Beam(At(Side,Low),At(Side,High),Width,Ghost);
            }
            if(I<=G.cfg.rungs()) Beam(At(-1.,High),At(1.,High),Width*.68,Ghost);
        }
        if(List.Num()) Translucent(Canvas,MoveTemp(List));
    }
    const auto Store=solar::Game::ladderStore();
    const FVector Point=Pickup?FVector(Store.x,Store.y,48.):FVector(-95.,Y,61.);
    FVector2D At;
    if(!Project(Point,At)) return;
    const float X=float((At.X-LeftMargin)/Unit),YTip=float((At.Y-TopMargin)/Unit)-26.f;
    if(X<101 || X>1339 || YTip<234 || YTip>697) return;
    const float T=YTip+float(4.*std::sin(G.elapsed*4.));
    const auto Tint=Pickup?Gold:Mint;
    for(int Pass=0;Pass<2;++Pass)
    {
        const float W=Pass?6.f:10.f;
        const auto Color=Pass?Tint:Ink;
        Line(X,T-30,X,T,W,Color);
        Line(X-13,T-14,X,T,W,Color);
        Line(X+13,T-14,X,T,W,Color);
    }
    const float W=Pickup?100.f:175.f;
    Round(X-.5f*W,T-72,W,33,8,Ink);
    Label(X,T-66,Pickup?TEXT("Leiter"):TEXT("Stellplatz"),18,Tint,W-8,true);
}
