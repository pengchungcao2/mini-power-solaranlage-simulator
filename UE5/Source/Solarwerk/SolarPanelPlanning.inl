// Use the measured exterior crossing, which can be on a gable or rear
// wall. The geometric front-door fallback need not be the chosen route.
struct FPanelGates
{
    solar::V Outside[8]{},Direction[8]{};
    int Count=0;
    FPanelGates(const solar::Build& B,const solar::UpgradeOffer& O)
    {
        if(!solar::Build::indoor(B.unitAnchor().face))return;
        bool Seen[4]{};
        for(int I=O.panels;I<O.panels+O.quantity && Count<8;++I){
            const int Port=solar::routing::channel(B,B.lines[I].port);
            const bool Shared=B.branchCount(Port)>1;
            if(Shared && Seen[Port])continue;
            if(Shared)Seen[Port]=true;
            const auto Wire=Shared?B.trunk(Port):B.route(I);
            const int K=Wire.indoorFrom;
            if(!Wire.valid || K<1 || K>=Wire.size)continue;
            const auto Delta=Wire.points[K-1]-Wire.points[K];
            if(Delta.size()<.01)continue;
            Outside[Count]=Wire.points[K-1];
            Direction[Count++]=Delta*(1./Delta.size());
        }
    }
};

// The site camera is locked to the selected installation surface while
// dragging. Both projection and picking use the same metre-independent
// centre plane, including the standoff above a pitched roof.
struct FPanelPlanFrame
{
    solar::Bounds Limits;
    FVector Origin,Along,Across,Out,Eye,Aim,Back,Top;
    double Lens;
    FPanelPlanFrame(const solar::Build& B,const solar::UpgradeOffer& O,bool Review,double Focal)
        : Limits(B.panelBounds(O.site)), Lens(Focal)
    {
        using namespace solarpaint;
        const int I=O.panels;
        const bool Wall=B.panelVertical(I);
        const double Grade=B.panelRoof(I)?std::tan(B.house().slope*solar::rad):0.;
        Across=FVector::RightVector;
        Along=Wall?FVector::UpVector:FVector(1.,0.,Grade);
        Out=FVector::CrossProduct(Along,Across).GetSafeNormal();
        const auto Ref=B.panelAnchor(I);
        Origin=P(B.center(I))-Along*Ref.u-Across*Ref.v;
        if(Wall){
            Limits.lo-=B.panelHeight(I)*.53;
            Limits.hi+=B.panelHeight(I)*.53;
        }
        // Keep +Y to the right and +X (or facade height) upwards even if
        // the selected module has been turned independently.
        Back=(Wall?FVector(-1.,0.,Review && B.balcony()?1.37:.26):FVector(-std::max(.39,Grade+.11),0.,1.)).GetSafeNormal();
        Top=FVector::CrossProduct(Across,Back);
        Aim=At((Limits.lo+Limits.hi)*.5,0.);
        const FPanelGates Gates(B,O);
        auto Include=[&](auto Visit){
            if(!Review){
                for(double U:{Limits.lo,Limits.hi})for(double Side:{-1.,1.})
                    for(double Depth:{-28.,30.})Visit(At(U,Limits.side*Side)+Out*Depth);
                return;
            }
            // Confirming a quote brings the destination and the new array
            // into one shot. Indoor cables are followed to the facade.
            for(int K=I;K<I+O.quantity;++K)
                for(double S:{-1.,1.})for(double T:{-1.,1.})for(double Z:{-15.,18.})
                    Visit(P(B.local(K,S*(B.panelHeight(K)*.5+5.),T*(B.panelWidth(K)*.5+5.),Z)));
            if(solar::Build::indoor(B.unitAnchor().face)){
                for(int K=0;K<Gates.Count;++K)Visit(P(Gates.Outside[K]));
            }else{
                for(int S=0;S<(B.luna()?2:B.stationCount());++S)
                    for(double T:{-41.,41.})for(double Z:{0.,B.luna() && S?B.lunaHeight()+6.:88.+UpgradeStack(B,S)})
                        Visit(P(B.unitAt(0.,B.stationOffset(S)+T,Z)));
            }
        };
        double Left=1.e7,Right=-1.e7,Low=1.e7,High=-1.e7;
        Include([&](FVector Point){
            const auto Delta=Point-Aim;
            const double X=FVector::DotProduct(Delta,Across),Y=FVector::DotProduct(Delta,Top);
            Left=std::min(Left,X);Right=std::max(Right,X);
            Low=std::min(Low,Y);High=std::max(High,Y);
        });
        Aim+=Across*((Left+Right)*.5)+Top*((Low+High)*.5);
        double Distance=420.;
        Include([&](FVector Point){
            const auto Delta=Point-Aim;
            const double X=FVector::DotProduct(Delta,Across),Y=FVector::DotProduct(Delta,Top);
            const double Fit=std::max(std::abs(X)/292.,std::abs(Y)/242.);
            Distance=std::max(Distance,Lens*Fit+FVector::DotProduct(Delta,Back));
        });
        Aim+=Across*(Distance*24./Lens);
        Eye=Aim+Back*Distance;
    }
    FVector At(double U,double V) const {return Origin+Along*U+Across*V;}
    FVector Ray(double X,double Y) const
    {
        return -Back+Across*((X-720.)/Lens)+Top*((405.-Y)/Lens);
    }
    bool Point(const solar::Build& B,int I,double X,double Y,solar::Anchor& Result) const
    {
        const auto R=Ray(X,Y);
        const double Dot=FVector::DotProduct(R,Out);
        if(Dot>=-.001)return false;
        const double D=FVector::DotProduct(Origin-Eye,Out)/Dot;
        if(D<=0.)return false;
        const auto P=Eye+R*D;
        Result={B.panelFace(I),B.panelVertical(I)?P.Z:P.X,P.Y};
        return Limits.inside(Result);
    }
    int Hit(const solar::Build& B,const solar::UpgradeOffer& O,double X,double Y,bool Installed=false) const
    {
        using namespace solarpaint;
        const auto R=Ray(X,Y);
        int Best=-1;
        double Near=1.e7;
        for(int K=0;K<(Installed?B.count:O.quantity);++K){
            const int I=Installed?K:O.panels+K;
            if(Installed && B.panelSite(I)!=O.site) continue;
            const auto N=P(B.normal(I)),Center=P(B.center(I));
            const double Dot=FVector::DotProduct(R,N);
            if(std::abs(Dot)<.001)continue;
            const double D=FVector::DotProduct(Center-Eye,N)/Dot;
            if(D<=0. || D>=Near)continue;
            const auto Delta=Eye+R*D-Center;
            if(std::abs(FVector::DotProduct(Delta,P(B.upAxis(I))))>B.panelHeight(I)*.5+1. ||
               std::abs(FVector::DotProduct(Delta,P(B.sideAxis(I))))>B.panelWidth(I)*.5+1.)continue;
            Near=D;
            Best=K;
        }
        return Best;
    }
};

static bool DraftLayout(const ASolarPawn& Pawn,solar::Build& View,solar::UpgradeOffer& O)
{
    const auto& G=Pawn.Session;
    if(G.upgrade.phase!=solar::UpgradePhase::Idle)return false;
    if(Pawn.UpgradePlan==solar::movePanelScreen)
    {
        View=G.movePreview();
        O.panels=Pawn.UpgradePanelSlot;
        if(O.panels<0 || O.panels>=View.count) return false;
        O.quantity=1;
        O.site=View.panelSite(O.panels);
        return true;
    }
    O=G.panelOffer(G.panelQuantity());
    if(!O.valid() || O.panels!=G.cfg.count || !solar::retrofit::panelPreview(View,O))return false;
    return O.panels+O.quantity==View.count;
}

// Flat planning marks only. These are never added to the installed system
// or to the irradiance model.
void ReservedAreas(const solar::Build& B)
{
    using namespace solarpaint;
    for(int K=0;K<B.zones;++K)
    {
        const auto& Z=B.zone[K];
        const auto F=Z.at.face;
        auto At=[&](double X,double Y)
        {
            const double U=Z.at.u+X*Z.halfU,V=Z.at.v+Y*Z.halfV;
            if(F==solar::Face::Terrace) return FVector(-9.,V,U);
            if(F==solar::Face::Ground && B.fence()) return FVector(330.,V,U);
            return P(B.surface({F,U,V})+B.out(F)*6.);
        };
        constexpr int Red=0xf96347;
        for(double S:{-1.,1.})
        {
            Beam(At(S,-1.),At(S,1.),3.,Red);
            Beam(At(-1.,S),At(1.,S),3.,Red);
        }
        for(double A=-1.75;A<2.;A+=.5)
            Beam(At(std::max(-1.,A-1.),std::min(1.,A+1.)),
                 At(std::min(1.,A+1.),std::max(-1.,A-1.)),1.6,Red);
    }
}

void PanelPlan(const solar::Build& B,const solar::UpgradeOffer& O,int Slot,bool Review,bool Failed,bool Installed=false)
{
    using namespace solarpaint;
    ReservedAreas(B);
    constexpr int Coral=0xff4a34;
    const int Active=O.panels+std::clamp(Slot,0,O.quantity-1);
    const int Accent=Failed?Coral:Gold;
    if(!Installed && B.groupedPV()){
        // Existing panels may now share a branch with the new ones. Draw
        // their updated short leads and the four trunk routes only once.
        const int Input=B.lines[Active].port%4;
        for(int I=0;I<O.panels;++I)
            Harness(B,I,Review || B.lines[I].port%4==Input,true,0.,false,true);
    }
    const FPanelPlanFrame Frame(B,O,Review,1477.);
    const auto Area=Frame.Limits;
    // A restrained perimeter and two alignment guides stay on the face,
    // behind the module, so the existing system remains legible.
    if(!Review){
        const double Setback=B.panelVertical(Active)?0.:B.panelSite(Active)==solar::Site::Tile?11.:
            P(B.center(Active)).Z-B.surface(B.panelAnchor(Active)).z-2.;
        auto Face=[&](double U,double V){return Frame.At(U,V)-Frame.Out*Setback;};
        auto Dashes=[&](FVector A,FVector Z,double Width,int Ink){
            const int Count=std::clamp(int((Z-A).Size()/29.),1,66);
            for(int K=0;K<Count;++K){
                const auto Start=FMath::Lerp(A,Z,double(K)/Count);
                const auto End=FMath::Lerp(A,Z,(K+.58)/Count);
                Beam(Start,End,Width,Ink);
            }
        };
        for(double Side:{-Area.side,Area.side})
            Dashes(Face(Area.lo,Side),Face(Area.hi,Side),2.95,Mint);
        for(double U:{Area.lo,Area.hi})
            Dashes(Face(U,-Area.side),Face(U,Area.side),2.95,Mint);
        const auto Target=B.panelAnchor(Active);
        Dashes(Face(Area.lo,Target.v),Face(Area.hi,Target.v),1.86,Accent);
        Dashes(Face(Target.u,-Area.side),Face(Target.u,Area.side),1.86,Accent);
    }
    for(int K=0;K<O.quantity;++K){
        const int I=O.panels+K;
        const bool Focus=I==Active && !Review;
        const auto N=P(B.normal(I)),U=P(B.upAxis(I)),V=P(B.sideAxis(I));
        const double H=B.panelHeight(I)*.5,W=B.panelWidth(I)*.5;
        if(!Installed){
            Mount(B,I);
            Module(B,I);
            for(auto Step:{solar::Step::Bolts,solar::Step::Clamp,solar::Step::WallAnchor,solar::Step::Brace}){
                if((Step==solar::Step::WallAnchor || Step==solar::Step::Brace) && B.panelSite(I)!=solar::Site::Wall)continue;
                for(int J=0;J<B.joints(I,Step);++J)Fastener(B,I,J,Step,true);
            }
            Harness(B,I,Focus || Review,true,0.,false,true);
        }
        auto Edge=[&](double X,double Y){return P(B.local(I,X,Y,4.2));};
        const int Ink=Focus?Accent:Mint;
        for(double S:{-1.,1.}){
            Beam(Edge(S*H,-W),Edge(S*H,W),Focus?3.9:2.55,Ink);
            Beam(Edge(-H,S*W),Edge(H,S*W),Focus?3.9:2.55,Ink);
            if(!Focus)continue;
            for(double T:{-1.,1.}){
                const auto Corner=Edge(S*(H-3.),T*(W-3.))+N*1.6;
                Beam(Corner,Corner-U*(S*17.),5.5,Accent);
                Beam(Corner,Corner-V*(T*17.),5.5,Accent);
            }
        }
        if(Focus){
            const auto Center=Edge(0.,0.)+N*2.;
            for(double S:{-1.,1.})for(const auto Axis:{U,V}){
                const auto Tip=Center+Axis*(S*23.);
                const auto Cross=FVector::CrossProduct(Axis,N);
                Beam(Center+Axis*(S*4.),Tip,3.8,Accent);
                for(double T:{-1.,1.})Beam(Tip,Tip-Axis*(S*7.7)+Cross*(T*6.),3.8,Accent);
            }
        }
    }
    if(!solar::Build::indoor(B.unitAnchor().face)){
        const int Station=B.stationFor(Active);
        const double V=B.stationOffset(Station),H=79.+UpgradeStack(B,Station);
        auto Marker=[&](double X,double Y){return P(B.unitAt(X,V+Y,H));};
        for(double S:{-1.,1.})for(double T:{-1.,1.}){
            const auto C=Marker(S*29.,T*43.);
            Beam(C,Marker(S*12.,T*43.),3.72,Gold);
            Beam(C,Marker(S*29.,T*26.),3.72,Gold);
        }
    }else{
        const FPanelGates Gates(B,O);
        for(int K=0;K<Gates.Count;++K){
            const auto C=P(Gates.Outside[K]),N=P(Gates.Direction[K]);
            Beam(C-N*3.,C+N*6.,12.,Iron,true);
            Beam(C+N*6.,C+N*8.,10.,Gold,true);
        }
    }
}
