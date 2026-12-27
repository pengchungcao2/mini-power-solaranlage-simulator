// Included in FSolarPainter. Only the player's shell receives this object.
// Capture the actual window and door reveals as each elevation is drawn,
// including the extra ground-floor windows on the apartment block.
struct FExterior
{
    const solar::HouseDesign& Scheme;
    struct FCut
    {
        double L,R,B,T;
        bool Entry;
    };
    struct FWall
    {
        FCut Cut[10]{};
        int Count=0;
        bool Open(double U,double Z,double Margin) const
        {
            for(int I=0;I<Count;++I)
            {
                const auto& C=Cut[I];
                if(U>C.L-Margin && U<C.R+Margin && Z>C.B-Margin && Z<C.T+Margin) return true;
            }
            return false;
        }
    };
    FWall Walls[4]{};
    explicit FExterior(const solar::HouseDesign& In) : Scheme(In) {}
    void Aperture(bool Back,bool End,double U,double Z,double Width,double Height,bool Entry=false)
    {
        if(!Scheme.material) return;
        auto& Side=Walls[2*int(End)+int(Back)];
        if(Side.Count>=int(std::size(Side.Cut))) return;
        const double Lip=Entry?3.9:4.85;
        Side.Cut[Side.Count++]={U-Width*.5-Lip,U+Width*.5+Lip,Z-Height*.5-Lip,Z+Height*.5+Lip,Entry};
    }
    int Paint(int Original) const { return solar::exterior::wall(Scheme.material,Scheme.facade,Original); }
    int Trim(int Original) const { return solar::exterior::frame(Scheme.frame,Original); }
};

// The finish projects less than 2 cm beyond the pickable wall. Existing
// cable trays, casements, thresholds and mounting points stay in place.
void ExteriorDetails(const solar::Build& B,const FExterior& HouseFinish)
{
    using namespace solarpaint;
    using solar::exterior::tint;
    const int Style=HouseFinish.Scheme.material;
    if(B.park()) return;
    const auto H=B.house();
    if(HouseFinish.Scheme.roof && H.slope>0. && B.homeStyle==2 && !B.wall() && !B.balcony())
    {
        // A folded zinc cap over the two existing tile overhangs keeps
        // different roof colours from interleaving along the party wall.
        // Its outer folds stay below the mounting plane, within 24 cm of
        // the adjoining wall and outside the large roof's panel area.
        const double Joint=B.twinY()*.5,Half=H.halfWidth+24.-Joint;
        const double Span=(H.right-H.left)*.5/std::cos(H.slope*solar::rad);
        for(double Side:{-1.,1.})
        {
            const FQuat Pitch=Tilt(-H.slope*Side);
            const FVector Eave(Side<0.?H.left:H.right,Joint,H.edgeZ);
            const FVector Mid=Eave+Pitch.RotateVector(FVector(-Side*Span*.5,0.,0.));
            Part(Mid+Pitch.RotateVector(FVector(0.,0.,2.46)),FVector(Span+.5,Half*2.,.56),Zinc,Pitch);
            for(double Fold:{-Half,Half})
                Part(Mid+Pitch.RotateVector(FVector(0.,Fold,-.32)),FVector(Span+1.,1.24,6.1),Iron,Pitch);
        }
        const double Ridge=H.ridge(),Z=H.roofZ(Ridge)-3.;
        Beam({Ridge,Joint-Half,Z},{Ridge,Joint+Half,Z},21.8,Zinc,true);
    }
    if(!Style) return;
    const int Paint=HouseFinish.Paint(0),Wood=solar::exterior::oak;
    const double Plinth=B.balcony()?38.:B.roof()?34.:B.wall()?32.:36.;
    const double Eaves=H.edgeZ-(H.slope>0.?12.:20.);
    const int Levels=B.balcony()?3:B.roof() && !B.upperFloor()?1:2;
    const double Break=B.balcony()?302.:286.;
    for(int Face=0;Face<4;++Face)
    {
        const auto& Wall=HouseFinish.Walls[Face];
        const bool End=Face>=2;
        if(Face==3 && B.homeStyle==2 && !B.wall() && !B.balcony()) continue;
        const double S=(Face%2)?1.:-1.;
        const double Plane=End?S*H.halfWidth:S<0.?H.front:H.back;
        const double Left=End?H.front:-H.halfWidth,Right=End?H.back:H.halfWidth;
        const bool Pitched=End && H.slope>0.;
        auto Cap=[&](double U) { return Pitched?H.roofZ(U)-16.:Eaves; };
        auto Point=[&](double U,double Z,double Offset)
        { return End?FVector(U,Plane+S*Offset,Z):FVector(Plane+S*Offset,U,Z); };
        auto Dimensions=[&](double W,double T,double High)
        { return End?FVector(W,T,High):FVector(T,W,High); };
        // Slice one panel into the rectangles outside its openings. This
        // handles partial-width boards at both jambs without a mesh boolean.
        auto Sheet=[&](auto&& Self,double L,double R,double Low,double High,double D,int Tone,int Start) -> void
        {
            if(R-L<.12 || High-Low<.12) return;
            for(int I=Start;I<Wall.Count;++I)
            {
                const auto& C=Wall.Cut[I];
                if(R<=C.L || L>=C.R || High<=C.B || Low>=C.T) continue;
                Self(Self,L,C.L,Low,High,D,Tone,I+1);
                Self(Self,C.R,R,Low,High,D,Tone,I+1);
                Self(Self,std::max(L,C.L),std::min(R,C.R),Low,C.B,D,Tone,I+1);
                Self(Self,std::max(L,C.L),std::min(R,C.R),C.T,High,D,Tone,I+1);
                return;
            }
            Part(Point((L+R)*.5,(Low+High)*.5,(D-.12)*.5),Dimensions(R-L,D+.12,High-Low),Tone);
        };
        auto Strip=[&](double L,double R,double Low,double High,double D,int Tone)
        {
            L=std::max(L,Left);
            R=std::min(R,Right);
            Sheet(Sheet,L,R,std::max(Plinth,Low),std::min(High,std::min(Cap(L),Cap(R))),D,Tone,0);
        };
        auto Spot=[&](double U,double Z,double D,double Diameter,int Tone)
        {
            if(U<Left+1. || U>Right-1. || Z<Plinth+1. || Z>Cap(U)-1. || Wall.Open(U,Z,Diameter)) return;
            Beam(Point(U,Z,D-.3),Point(U,Z,D+.23),Diameter,Tone,true);
        };
        const double Width=Right-Left;
        const int Chalk=HouseFinish.Scheme.facade==1?0xe7e1d6:0xf5f2e9;
        if(Style==1)
        {
            // Light sand render with raised corner returns and a drip bead.
            for(double L:{Left,Right-9.}) Strip(L,L+9.,Plinth,Eaves,1.05,Chalk);
            Strip(Left,Right,Plinth,Plinth+2.,1.24,Zinc);
        }
        else if(Style==3)
        {
            // Roughly 140 mm vertical boards and a dark open joint. Stagger
            // the colour grain without creating a material per board.
            const int N=std::max(1,int(std::round(Width/14.9)));
            const double Pitch=Width/N;
            for(int I=0;I<N;++I)
            {
                const double L=Left+I*Pitch,R=L+Pitch;
                const int Batch=(I*37+I*I*13+Face*23)%17;
                Strip(L+.5,R-.5,Plinth,std::max(Cap(L),Cap(R)),1.28,
                      tint(Paint,Batch<5?-6:Batch>13?5:0));
                Strip(R-.5,R+.5,Plinth,std::max(Cap(L),Cap(R)),.32,0x342c28);
            }
            for(double L:{Left,Right-5.}) Strip(L,L+5.,Plinth,Eaves,1.65,tint(Paint,-6));
            for(int I=0;I+1<Levels;++I)
                Strip(Left,Right,Break+I*284.-.7,Break+I*284.+.7,1.47,Iron);
        }
        else if(Style==4)
        {
            // Large-format fibre cement with continuous expansion joints,
            // cut returns and unobtrusive rivets near each panel edge.
            const int N=std::max(1,int(std::ceil(Width/122.)));
            const int Rows=std::max(1,int(std::ceil((Eaves-Plinth)/291.)));
            const double Across=Width/N,Rise=(Eaves-Plinth)/Rows;
            for(int I=0;I<N;++I)
            {
                const double L=Left+I*Across,R=L+Across;
                if(I) Strip(L-.48,L+.48,Plinth,Cap(L),.29,Dark);
                for(int J=0;J<Rows;++J)
                {
                    const double Low=Plinth+J*Rise,High=Low+Rise;
                    const int Batch=(I+J*3+Face)%7;
                    Strip(L+.46,R-.46,Low+.46,High-.46,.91,tint(Paint,Batch==1?-4:Batch==5?4:0));
                    for(double U:{L+5.,R-5.}) for(double Z:{Low+7.,High-7.})
                        Spot(U,Z,.91,1.31,Zinc);
                }
            }
            for(int I=1;I<=Rows;++I)
            {
                const double Z=Plinth+Rise*I;
                Strip(Left,Right,Z-.48,Z+.48,.35,Dark);
            }
            for(double L:{Left,Right-2.}) Strip(L,L+2.,Plinth,Eaves,1.39,Iron);
        }
        else if(Style==5)
        {
            // Post and beam infill. Work between the actual jambs, leaving
            // complete, unobstructed panels for the diagonal braces.
            auto Brace=[&](double A,double Bottom,double C,double Top)
            {
                const double Across=C-A,Rise=Top-Bottom;
                if(std::abs(Across)<54. || Rise<65.) return;
                const double Length=std::sqrt(Across*Across+Rise*Rise);
                const auto Axis=End?-FVector::RightVector:FVector::ForwardVector;
                Part(Point((A+C)*.5,(Bottom+Top)*.5,.51),Dimensions(Length,1.32,11.8),
                     tint(Wood,6),FQuat(Axis,std::atan2(Rise,Across)));
            };
            for(int Level=0;Level<Levels;++Level)
            {
                const double Bottom=Level?Break+(Level-1)*284.:Plinth+6.6;
                const double Top=Level+1==Levels?Eaves-9.:Break+Level*284.;
                Strip(Left,Right,Bottom-6.6,Bottom+6.6,1.52,Wood);
                if(Level+1==Levels) Strip(Left,Right,Top-7.,Top+7.,1.54,Wood);
                struct FSpan { double L,R; };
                FSpan Bays[10];
                int Count=0;
                for(int I=0;I<Wall.Count;++I)
                {
                    const auto& C=Wall.Cut[I];
                    if(C.T<Bottom || C.B>Top) continue;
                    Bays[Count++]={C.L-11.,C.R+11.};
                    Strip(C.L-11.,C.L,Bottom,Top,1.43,Wood);
                    Strip(C.R,C.R+11.,Bottom,Top,1.43,Wood);
                    Strip(C.L,C.R,C.T,C.T+10.,1.39,tint(Wood,-5));
                    if(!C.Entry) Strip(C.L,C.R,C.B-10.,C.B,1.39,tint(Wood,-5));
                    for(double U:{C.L-5.5,C.R+5.5})
                        for(double Z:{Bottom,Top}) Spot(U,Z,1.54,2.1,0x382a23);
                }
                std::sort(Bays,Bays+Count,[](const FSpan& A,const FSpan& C){return A.L<C.L;});
                double Start=Left+13.;
                for(int I=0;I<=Count;++I)
                {
                    const double Stop=I==Count?Right-13.:Bays[I].L;
                    const double Gap=Stop-Start;
                    const int N=std::max(1,int(std::ceil(Gap/250.)));
                    for(int J=0;J<N;++J)
                    {
                        const double L=Start+Gap*J/N,R=Start+Gap*(J+1)/N;
                        if(J) Strip(L-6.,L+6.,Bottom,Top,1.41,Wood);
                        const bool LeanLeft=L+R>Left+Right;
                        if(R-L>90.) Brace(LeanLeft?R:L,Bottom+3.,LeanLeft?L:R,Top-3.);
                        else if(R-L>18.) Strip(L,R,(Top+Bottom)*.5-5.,(Top+Bottom)*.5+5.,1.32,Wood);
                    }
                    if(I<Count) Start=std::max(Start,Bays[I].R);
                }
            }
            for(double L:{Left,Right-13.}) Strip(L,L+13.,Plinth,Eaves,1.74,Wood);
            if(Pitched)
            {
                const double Mid=H.ridge();
                Strip(Mid-6.,Mid+6.,Eaves,Cap(Mid),1.44,Wood);
                const double Upper=H.edgeZ+121.;
                if(Cap(Mid)>Upper+33.)
                {
                    Strip(Mid-66.,Mid+66.,Upper,Upper+10.,1.34,tint(Wood,-5));
                    for(double Side:{-1.,1.})
                    {
                        const double U=Mid+Side*62.;
                        Strip(U-5.5,U+5.5,Eaves-9.,Cap(U),1.49,Wood);
                        const double W=Mid+Side*Width*.41;
                        Brace(W,Eaves-7.,U,Cap(U)-20.);
                    }
                }
            }
        }

        for(int I=0;I<Wall.Count;++I)
        {
            const auto& C=Wall.Cut[I];
            if(Style==2)
            {
                // The scan already carries the running bond. A soldier
                // course uses the weathered clay scan on individual headers
                // so no horizontal mortar lines run through the lintel.
                if(C.Entry) continue;
                const double L=C.L-6.,R=C.R+6.;
                const double Base=C.T+.3,High=std::min({Base+24.,Cap(L)-1.,Cap(R)-1.});
                if(High<Base+6.) continue;
                const int N=std::max(1,int(std::round((R-L)/8.3)));
                const double Pitch=(R-L)/N;
                Strip(L,R,Base-.4,High+.3,.48,0xb9b4a9);
                for(int J=0;J<N;++J)
                {
                    const int Mix=(J*17+I*3+Face)%11;
                    Strip(L+J*Pitch+.5,L+(J+1)*Pitch-.5,Base,High,1.53,
                          tint(Paint,Mix<3?-7:Mix>8?10:4));
                }
            }
            else if(Style!=5)
            {
                const double W=Style==1?5.8:Style==3?4.6:2.2;
                const int Tone=Style==1?Chalk:Style==3?tint(Paint,-18):Iron;
                Strip(C.L-W,C.L,C.B,C.T,1.74,Tone);
                Strip(C.R,C.R+W,C.B,C.T,1.74,Tone);
                Strip(C.L-W,C.R+W,C.T,C.T+W,1.81,Tone);
                if(!C.Entry) Strip(C.L-W,C.R+W,C.B-W,C.B,1.72,Tone);
            }
        }
    }
}
