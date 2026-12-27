    // Window leaves, seals, aluminium sills and compact roll shutters. The
    // façade dimensions also define the openings excluded by the planner.
    void Window(double X,double Y,double Z,double W,double H,bool Back=false,bool Pale=false,
                bool EndWall=false,bool Transom=false,bool Close=true,FExterior* Exterior=nullptr)
    {
        using namespace solarpaint;
        const double Sign=Back?1.:-1.;
        auto Block=[&](double D,double V,double U,double T,double Width,double Height,int Rgb)
        {
            if(EndWall) Box(X+V,Y+Sign*D,Z+U,Width,T,Height,Rgb);
            else Box(X+Sign*D,Y+V,Z+U,T,Width,Height,Rgb);
        };
        // Work in the same outward-facing coordinates on all four walls.
        // A sloping fold catches the moving sun without a painted highlight.
        const double Facing=EndWall?Sign*90.:(Back?0.:180.);
        auto Fold=[&](double D,double V,double U,double T,double Width,double Height,int Rgb,double Slope,double Turn=0.)
        {
            const FVector At=EndWall?FVector(X+V,Y+Sign*D,Z+U):FVector(X+Sign*D,Y+V,Z+U);
            Part(At,FVector(T,Width,Height),Rgb,FRotator(Slope,Facing+Turn,0.).Quaternion());
        };
        if(Exterior) Exterior->Aperture(Back,EndWall,EndWall?X:Y,Z,W,H);
        const int Original=Pale?White:0x343b3e;
        const int Frame=Exterior?Exterior->Trim(Original):Original;
        const int Bay=int(std::floor((Y+72.)/246.));
        const int Room=int(std::abs(X*.071+Y*.037+Z*.047))+(Back?3:0);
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

        const int GlassTone=(Bay+int(Z/276.)+(Back?1:0))%3==0?WindowLit:WindowCool;
        const bool Fanlight=Transom || H>216.;
        const double Cross=H*.253,Lower=Cross-4.2,Upper=Cross+4.2;
        const double PaneWidth=(ClearW-10.)*.5;
        Solid(5.14,0.,0.,10.,ClearH,Rubber);
        for(double Side:{-1.,1.})
        {
            const double V=Side*(PaneWidth*.5+5.);
            auto Pane=[&](double Bottom,double Top)
            {
                Solid(3.05,V,(Top+Bottom)*.5,PaneWidth,Top-Bottom,GlassTone);
            };
            if(Fanlight)
            {
                Pane(-ClearH*.5,Lower);
                Pane(Upper,ClearH*.5);
                Solid(5.31,V,Cross,PaneWidth,8.4,Rubber);
                Block(5.97,V,Cross,1.56,PaneWidth,5.3,Frame);
            }
            else Pane(-ClearH*.5,ClearH*.5);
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
            // Stacked linen hangs below the fanlight. Vary how far each
            // curtain is drawn without changing the daylight/night glass.
            const int Folds=2+(Room+(Side>0.?Room/3:1))%(W<130.?3:5);
            const bool Linen=Room%3!=0;
            const double Drop=Fanlight?Lower+ClearH*.5-.16:ClearH;
            const double Hem=(Drop-ClearH)*.5;
            // Some rooms have the curtains completely drawn back. Alternate
            // the two fabric normals in the reveal instead of printing stripes.
            const int Drawn=Close && Room%5==1?0:Folds;
            for(int J=0;J<Drawn;++J)
            {
                const double V=Side*(W*.5-9.9-J*5.2);
                if(Close)
                {
                    const double Twist=Side*Sign*(EndWall?-1.:1.)*(J%2?14.:17.);
                    Fold(5.26,V+Side*1.3,Hem,.32,2.74,Drop,Linen?0x777e7a:0x40525d,0.,Twist);
                    Fold(5.26,V-Side*1.3,Hem,.32,2.74,Drop,Linen?0x9d9e91:0x5b6b70,0.,-Twist);
                }
                else Block(4.9,V,Hem,.55,5.2,Drop,Linen?0x777e7a:0x40525d);
            }
            if(Close && !EndWall && Side>0.)
            {
                Block(6.86,2.1,-8.,1.,2.05,7.5,Iron);
                Block(7.72,2.1,-8.,1.4,1.3,1.4,Alloy);
                Block(8.62,2.1,-13.,1.,1.54,11.8,Zinc);
            }
        }
        if(H<216.)
        {
            // Folded aluminium drip, raised end caps and a shaded underside.
            Fold(7.86,0.,-H*.5-1.35,16.18,W+9.9,1.84,Zinc,-5.);
            Block(15.69,0.,-H*.5-2.91,1.,W+9.9,3.2,Zinc);
            if(Close)
            {
                Fold(15.07,0.,-H*.5-4.08,1.58,W+9.9,.45,Iron,-18.);
                Block(7.7,0.,-H*.5-2.79,13.7,W+8.8,.69,Iron);
            }
            for(double Side:{-1.,1.}) Fold(8.,Side*(W*.5+4.),-H*.5+.44,15.95,1.62,4.72,Iron,-5.);
            const int Slats=EndWall?2:Room%6==0?14:Room%5==1?0:1+Room%7;
            Block(8.,0.,H*.5-1.,9.,W+1.,8.,Frame);
            Block(9.,0.,H*.5-5.,6.,W-7.,1.4,Rubber);
            for(int J=0;J<Slats;++J)
                Fold(8.1,0.,H*.5-7.5-3.36*J,1.15,W-8.2,3.18,Pale?0xc1bcb3:0x5c6366,6.);
            Block(8.45,0.,H*.5-6.58-3.36*Slats,1.8,W-8.,2.15,Frame);
        }
        else Block(5.8,0.,-H*.5+3.,2.3,W,5.,Zinc);
    }

    void RoofWindows(const solar::Build& B,const solar::Home& Home,double ShellWidth,FExterior& Exterior)
    {
        using namespace solarpaint;
        if(B.upperFloor())
        {
            for(double Y:{-277.,12.,279.,468.}) Window(Home.front,Y,438.,138.,158.,false,false,false,false,true,&Exterior);
            for(double Y:{-349.,-77.,246.}) Window(Home.back,Y,446.,147.,163.,true,false,false,false,true,&Exterior);
            const bool BeamFacade=B.design.material==5;
            Box(12.,0.,BeamFacade?286.:291.,10.,ShellWidth+4.,8.,BeamFacade?solar::exterior::oak:Zinc);
            for(double Y:{-277.,279.})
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
        for(double Y:{-277.,12.,279.}) Window(Home.front,Y,154.,163.,181.,false,false,false,true,true,&Exterior);
    }
