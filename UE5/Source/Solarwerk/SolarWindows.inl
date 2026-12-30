    // The player house is assembled from the same casements as the other
    // houses. Record the rough openings while fitting them, so the masonry
    // and finish can follow changes to the storeys and shell independently.
    struct FWallJoinery
    {
        struct FOpening
        {
            double U,Z,W,H;
            int Face,Room;
            bool Entry;
        };
        FOpening Bay[40]{};
        int Count=0;
        double Height=0.;
        bool Cut(double U,double Z,double W,double H,int Face,int Room,bool Entry=false)
        {
            // Attic lights sit on the separate triangular gable construction.
            if(Z+H*.5+5.>Height || Count>=int(std::size(Bay))) return false;
            Bay[Count++]={U,Z,W,H,Face,Room,Entry};
            return true;
        }
        // Intersect masonry and vertical siding with the same set of cuts.
        // The extra tenth of a centimetre on siding keeps the return visible.
        template<class Draw>
        void Between(int Face,double L,double R,double B,double T,double Margin,const Draw& Emit,int Start=0) const
        {
            if(R<=L || T<=B) return;
            for(int I=Start;I<Count;++I)
            {
                const auto& A=Bay[I];
                if(A.Face!=Face) continue;
                const double Lip=(A.Entry?3.7:4.7)+Margin;
                const double X0=A.U-A.W*.5-Lip,X1=A.U+A.W*.5+Lip;
                const double Z0=A.Z-A.H*.5-Lip,Z1=A.Z+A.H*.5+Lip;
                if(R<=X0 || L>=X1 || T<=Z0 || B>=Z1) continue;
                Between(Face,L,X0,B,T,Margin,Emit,I+1);
                Between(Face,X1,R,B,T,Margin,Emit,I+1);
                Between(Face,std::max(L,X0),std::min(R,X1),B,Z0,Margin,Emit,I+1);
                Between(Face,std::max(L,X0),std::min(R,X1),Z1,T,Margin,Emit,I+1);
                return;
            }
            Emit((L+R)*.5,(B+T)*.5,R-L,T-B);
        }
    };
    FWallJoinery* Joinery=nullptr;
    static constexpr double WindowSetback=17.,RoomBack=46.,SashGlass=solar::drapery::SashGlass;

    // Window leaves, seals, aluminium sills and compact roll shutters. The
    // façade dimensions also define the openings excluded by the planner.
    void Window(double X,double Y,double Z,double W,double H,bool Back=false,bool Pale=false,
                bool EndWall=false,bool Transom=false,bool Close=true,FExterior* Exterior=nullptr)
    {
        using namespace solarpaint;
        const double Sign=Back?1.:-1.;
        const int Bay=int(std::floor((Y+72.)/246.));
        const int Room=int(std::abs(X*.071+Y*.037+Z*.047))+(Back?3:0);
        const bool Recessed=Exterior && Joinery &&
            Joinery->Cut(EndWall?X:Y,Z,W,H,int(EndWall)*2+int(Back),Room);
        const double Inset=Recessed?WindowSetback:0.;
        auto Block=[&](double D,double V,double U,double T,double Width,double Height,int Rgb)
        {
            if(EndWall) Box(X+V,Y+Sign*(D-Inset),Z+U,Width,T,Height,Rgb);
            else Box(X+Sign*(D-Inset),Y+V,Z+U,T,Width,Height,Rgb);
        };
        // Work in the same outward-facing coordinates on all four walls.
        // A sloping fold catches the moving sun without a painted highlight.
        const double Facing=EndWall?Sign*90.:(Back?0.:180.);
        auto Fold=[&](double D,double V,double U,double T,double Width,double Height,int Rgb,double Slope,double Turn=0.)
        {
            const FVector At=EndWall?FVector(X+V,Y+Sign*(D-Inset),Z+U):FVector(X+Sign*(D-Inset),Y+V,Z+U);
            Part(At,FVector(T,Width,Height),Rgb,FRotator(Slope,Facing+Turn,0.).Quaternion());
        };
        if(Exterior) Exterior->Aperture(Back,EndWall,EndWall?X:Y,Z,W,H);
        const int Original=Pale?White:0x343b3e;
        const int Frame=Exterior?Exterior->Trim(Original):Original;
        const int Reveal=Pale?0xaba9a4:0xbab9b1;
        // The studio's two clear left casements show the entire opening.
        // Build returns around it rather than sandwiching full sheets of
        // oak, rubber and glass a few millimetres apart across the view.
        // D grows outwards. Embed only the concealed back into the wall.
        const double ClearW=W-15.,ClearH=H-15.;
        auto Solid=[&](double Front,double V,double U,double Width,double Height,int Rgb)
        {
            Block((Front-.38)*.5,V,U,Front+.38,Width,Height,Rgb);
        };
        auto Border=[&](double Front,double OuterW,double OuterH,double InnerW,double InnerH,int Rgb)
        {
            for(double S:{-1.,1.})
            {
                Solid(Front,S*(OuterW+InnerW)*.25,0.,(OuterW-InnerW)*.5,OuterH,Rgb);
                Solid(Front,0.,S*(OuterH+InnerH)*.25,InnerW,(OuterH-InnerH)*.5,Rgb);
            }
        };
        if(Close)
        {
            Border(2.15,W+10.,H+10.,W+4.,H+4.,Reveal);
            Border(3.25,W+4.,H+4.,W,H,0x696b66);
            Border(4.,W,H,W-11.,H-11.,Frame);
            Border(4.34,W-11.,H-11.,ClearW,ClearH,Rubber);
        }
        else Border(4.,W+10.,H+10.,ClearW,ClearH,Frame);

        // One room in six keeps its light on overnight, two go dark late in
        // the evening and three early. See ASolarSet::Interior.
        const int Habit=((Bay*5+int(Z/276.)*3+(Back?2:0)+Room)%6+6)%6;
        const int GlassTone=Habit==0?WindowLit:Habit<3?WindowLate:WindowCool;
        // A single rear surface retains the selected room's dusk response.
        // The transparent sheet is added at SashGlass in FinishJoinery.
        if(Recessed) Block(Inset-RoomBack-.5,0.,0.,1.,W+10.,H+10.,GlassTone);
        const bool Fanlight=Transom || H>216.;
        const double Cross=H*.253,Lower=Cross-4.2,Upper=Cross+4.2;
        const double PaneWidth=(ClearW-10.)*.5;
        // Neighbours have solid walls. Fit a single clear sheet over the
        // lower opening and move the coloured backing behind the cloth.
        // A missing lens leaves the original opaque pane, with no cloth
        // attached to the outside of it.
        const double PaneTop=Fanlight?Lower:ClearH*.5;
        const auto Left=solar::drapery::hangFlat(ClearW,ClearH,PaneTop,Room,-1.,Close);
        const auto Right=solar::drapery::hangFlat(ClearW,ClearH,PaneTop,Room,1.,Close);
        const bool Glazed=!Recessed && (Left.strips || Right.strips) && FitWindowGlass(
            FVector(X+(EndWall?0.:Sign*SashGlass),Y+(EndWall?Sign*SashGlass:0.),Z+(PaneTop-ClearH*.5)*.5),
            FVector(PaneTop+ClearH*.5,ClearW,1.),FRotator(-90.,Facing,0.).Quaternion());
        Solid(5.14,0.,0.,10.,ClearH,Rubber);
        for(double Side:{-1.,1.})
        {
            const double V=Side*(PaneWidth*.5+5.);
            if(!Recessed) Solid(Glazed?solar::drapery::FlatBacking:SashGlass,V,(PaneTop-ClearH*.5)*.5,
                                PaneWidth,PaneTop+ClearH*.5,GlassTone);
            if(Fanlight)
            {
                if(!Recessed) Solid(SashGlass,V,(ClearH*.5+Upper)*.5,PaneWidth,ClearH*.5-Upper,GlassTone);
                Solid(5.31,V,Cross,PaneWidth,8.4,Rubber);
                Block(5.97,V,Cross,1.56,PaneWidth-.4,5.3,Frame);
            }
        }
        Block(5.6,0.,0.,2.55,7.8,H-9.,Frame);
        if(Close)
        {
            Block(6.9,0.,0.,.45,.65,H-9.,Rubber);
            Block(7.21,0.,H*.5+3.1,9.58,W+9.6,3.58,Reveal);
            Block(8.7,0.,H*.5-1.6,4.2,W-6.,1.4,Rubber);
        }
        for(double Side:{-1.,1.})
        {
            Block(5.1,Side*(W*.5-5.),0.,3.1,2.1,H-5.,Frame);
            Block(5.1,0.,Side*(H*.5-6.),2.,W-12.,2.2,Frame);
            Block(6.1,Side*(W*.5-.8),0.,9.2,4.7,H+2.,Frame);
            Block(6.4,0.,Side*(H*.5-.5),8.,W-6.3,4.3,Frame);
            if(Close)
            {
                Block(5.8,Side*(W*.5+3.25),0.,11.4,3.32,H+2.,Reveal);
                Block(7.7,Side*(W*.5-3.52),0.,3.8,.85,H-4.,Rubber);
                const double Handed=Side*Sign*(EndWall?-1.:1.);
                Fold(10.57,Side*(W*.5-3.06),0.,.88,.9,H-4.5,Frame,0.,-Handed*42.);
                Fold(6.75,Side*3.76,0.,.72,.8,H-10.,Frame,0.,Handed*42.);
            }
            if(Glazed)
            {
                const auto& Cloth=Side<0.?Left:Right;
                const bool Linen=Room%3!=0;
                for(int J=0;J<Cloth.strips;++J)
                {
                    const int Tone=J%2?(Linen?0x9d9e91:0x5b6b70):(Linen?0x777e7a:0x40525d);
                    Block(solar::drapery::FlatDepth,Cloth.centre+J*Cloth.step,Cloth.lift,
                          solar::drapery::FlatThickness,Cloth.width,Cloth.height,Tone);
                }
            }
            if(Close && !Recessed && !EndWall && Side>0.)
            {
                Block(6.86,2.1,-8.,1.,2.05,7.5,Iron);
                Block(7.72,2.1,-8.,1.4,1.3,1.4,Alloy);
                Block(8.62,2.1,-13.,1.,1.54,11.8,Zinc);
            }
        }
        if(H<216.)
        {
            // Folded aluminium drip, raised end caps and a shaded underside.
            const double Rise=Inset*.5*std::tan(5.*solar::rad);
            Fold(7.86+Inset*.5,0.,-H*.5-1.35+Rise,16.18+Inset,W+9.9,1.84,Zinc,-5.);
            Block(15.69+Inset,0.,-H*.5-2.91,1.,W+9.9,3.2,Zinc);
            if(Close)
            {
                Fold(15.07+Inset,0.,-H*.5-4.08,1.58,W+9.9,.45,Iron,-18.);
                Block(7.7+Inset*.5,0.,-H*.5-2.79,13.7+Inset,W+8.8,.69,Iron);
            }
            for(double Side:{-1.,1.})
                Fold(8.+Inset*.5,Side*(W*.5+4.),-H*.5+.44+Rise,15.95+Inset,1.62,4.72,Iron,-5.);
            const int Slats=EndWall?2:Room%6==0?14:Room%5==1?0:1+Room%7;
            Block(8.,0.,H*.5-1.,9.,W+1.,8.,Frame);
            Block(9.,0.,H*.5-5.,6.,W-7.,1.4,Rubber);
            for(int J=0;J<Slats;++J)
                Fold(8.1,0.,H*.5-7.5-3.36*J,1.15,W-8.2,3.18,Pale?0xc1bcb3:0x5c6366,6.);
            Block(8.45,0.,H*.5-6.58-3.36*Slats,1.8,W-8.,2.15,Frame);
        }
        else Block(5.8+Inset*.5,0.,-H*.5+3.,2.3+Inset,W,5.,Zinc);
    }

    // Four wall runs meet around a solid core. Only the outer 50 cm is
    // divided. Each opening is removed from the masonry before rendering,
    // including the doorway, which goes all the way down to the step.
    void WallReturns(const solar::Home& Home,int Wall)
    {
        const double Depth=Home.back-Home.front,Width=Home.halfWidth*2.,Height=Joinery->Height;
        constexpr double Skin=RoomBack+4.;
        Box((Home.front+Home.back)*.5,0.,Height*.5,Depth-2.*Skin,Width-2.*Skin,Height,Wall);
        for(int Face=0;Face<4;++Face)
        {
            const bool End=Face>=2;
            const double S=(Face%2)?1.:-1.;
            const double Outer=End?S*Home.halfWidth:S<0.?Home.front:Home.back;
            const double Left=End?Home.front+Skin:-Home.halfWidth;
            const double Right=End?Home.back-Skin:Home.halfWidth;
            const double Plane=Outer-S*Skin*.5;
            Joinery->Between(Face,Left,Right,0.,Height,0.,[&](double U,double Z,double W,double H)
            {
                if(End) Box(U,Plane,Z,W,Skin,H,Wall);
                else Box(Plane,U,Z,Skin,W,H,Wall);
            });
        }
    }

    void RoofWindows(const solar::Build& B,const solar::Home& Home,double ShellWidth,FExterior& Exterior)
    {
        using namespace solarpaint;
        if(B.upperFloor())
        {
            for(int I=0;I<=Home.frontWindows();++I) Window(Home.front,Home.frontBay(I),438.,138.,158.,false,false,false,false,true,&Exterior);
            for(double Y:{Home.rearBay(),-77.,246.}) Window(Home.back,Y,446.,147.,163.,true,false,false,false,true,&Exterior);
            const bool BeamFacade=B.design.material==5;
            const bool Siding=Joinery && !B.design.material && !B.design.facade;
            auto Course=[&](double A,double C)
            {
                if(!Joinery || BeamFacade)
                    Box(12.,(A+C)*.5,BeamFacade?286.:291.,10.,C-A,8.,BeamFacade?solar::exterior::oak:Zinc);
                else
                {
                    Box(13.45,(A+C)*.5,291.,4.7,C-A,6.1,0xaba9a4);
                    Part(FVector(11.9,(A+C)*.5,294.33),FVector(6.6,C-A,.86),Zinc,Tilt(7.));
                    Box(8.83,(A+C)*.5,292.7,.64,C-A,2.77,Zinc);
                }
            };
            Course(-ShellWidth*.5-2.,Siding?Home.doorY()-95.:ShellWidth*.5+2.);
            if(Siding) Course(Home.doorY()+95.,ShellWidth*.5+2.);
            for(double Y:{Home.leftBay(),Home.rightBay()})
            {
                // Keep the outside lip fixed and stop the trough in front
                // of the folded sill. Only the two brackets reach the wall.
                const double Trough=Home.front-28.;
                Box(Trough,Y,344.75,20.,154.,26.5,Timber);
                for(double Side:{-1.,1.})
                {
                    Box(Trough+Side*9.25,Y,360.,2.5,155.,4.,Dark);
                    Box(Trough,Y+Side*75.75,360.,16.,3.5,4.,Dark);
                }
                Box(Trough,Y,359.65,16.,148.,3.3,0x60432d);
                for(double V:{-53.,53.})
                {
                    Box(-24.,Y+V,345.,3.,5.,32.,Iron);
                    Box(-6.,Y+V,330.,40.,5.,3.,Iron);
                    Box(13.,Y+V,340.8,5.,5.,23.5,Iron);
                }
                // The detailed planter uses rooted plants instead of these
                // silhouettes. The trough and load brackets are shared.
                if(Joinery) continue;
                for(int I=-4;I<=4;++I)
                {
                    const double V=Y+16.*I;
                    const double Z=366.+4.*std::sin(I*2.7+Y);
                    Ellipsoid(FVector(Trough,V,Z),{24.,31.,26.},I%2?LeafA:LeafB);
                    Ellipsoid(FVector(-22.,V+2.,Z-4.),{14.,19.,I%3?16.:30.},I%2?LeafB:LeafA);
                    for(int J=0;J<3;++J)
                        Ellipsoid(FVector(-21.+J*2.,V+4.*(J-1),Z+5.+(J+I)%4),
                                  {6.,7.,6.},(I+J)%4?0xba3548:0xe49d87);
                }
            }
        }
        for(int I=0;I<Home.frontWindows();++I) Window(Home.front,Home.frontBay(I),154.,163.,181.,false,false,false,true,true,&Exterior);
    }
