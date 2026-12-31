                // Catalogue coordinates are centred on the floor, with -X in
                // front. All fittings use the parent rotation, including the
                // seat cushions, plants and plumbing.
                const double Depth=Shape.depth,Width=Shape.width;
                auto Pad=[&](double X,double Y,double Z,double D,double W,double H,int Ink,
                             double Pitch=0.,double Yaw=0.,double Roll=0.)
                {
                    Part(At(X,Y,Z),FVector(D,W,H),Ink,Turn*FRotator(Pitch,Yaw,Roll).Quaternion(),2);
                };
                auto Rod=[&](double X,double Y,double Z,double U,double V,double A,double Diameter,int Ink)
                {
                    Beam(At(X,Y,Z),At(U,V,A),Diameter,Ink,true);
                };
                auto Feet=[&](double X,double Y,double H,double Size,int Ink)
                {
                    for(double S:{-1.,1.}) for(double T:{-1.,1.})
                        Block(X*S,Y*T,H*.5,Size,Size,H,Ink);
                };
                auto Pull=[&](double X,double Y,double Z,double Span,int Ink)
                {
                    for(double S:{-1.,1.}) Front(X-1.6,Y+S*(Span*.5-1.5),Z,3.8,.85,Ink);
                    Rod(X-3.1,Y-Span*.5,Z,X-3.1,Y+Span*.5,Z,1.55,Ink);
                };
                auto Stack=[&](double X,double Y,double Z)
                {
                    Block(X,Y,Z+1.6,22.,32.,3.2,Cloth);
                    Block(X-1.,Y+.8,Z+4.4,21.,29.,2.4,Linen);
                    Block(X+.5,Y-1.,Z+7.,19.,25.,2.8,Clay);
                    Block(X-9.,Y-1.,Z+7.,.3,18.,1.2,Oat);
                };
                // Four pieces of stone form a real opening over a recessed
                // bowl. The underside is visible only inside the cupboard.
                auto Basin=[&](double X,double Y,double Z,double D,double W,int Lining)
                {
                    const double A=X-D*.5,C=X+D*.5,L=Y-W*.5,R=Y+W*.5;
                    const double FrontD=Depth*.5+A,BackD=Depth*.5-C;
                    Block(A-FrontD*.5,0.,Z-2.,FrontD,Width,4.,Porcelain);
                    Block(C+BackD*.5,0.,Z-2.,BackD,Width,4.,Porcelain);
                    Block(X,(L-Width*.5)*.5,Z-2.,D,L+Width*.5,4.,Porcelain);
                    Block(X,(R+Width*.5)*.5,Z-2.,D,Width*.5-R,4.,Porcelain);
                    Block(X,Y,Z-18.,D,W,2.,Lining);
                    Block(X,Y,Z-16.8,D-3.,W-3.,.5,Lining==Alloy?Flint:White);
                    for(double S:{-1.,1.})
                    {
                        Block(X+S*(D*.5-1.),Y,Z-8.5,2.,W,17.,Lining);
                        Block(X,Y+S*(W*.5-1.),Z-8.5,D-4.,2.,17.,Lining);
                        Block(X+S*D*.5,Y,Z+.25,2.,W+2.,.5,Lining);
                        Block(X,Y+S*W*.5,Z+.25,D-2.,2.,.5,Lining);
                    }
                    Disc(X+3.,Y,Z-16.1,8.,8.,1.,Iron);
                    Disc(X+3.,Y,Z-15.5,5.,5.,.65,Alloy);
                    for(double S:{-1.,1.}) Block(X+3.,Y+S,Z-15.1,3.,.65,.3,Dark);
                    Block(C-2.1,Y,Z-5.,.55,8.,1.2,Iron);
                };
                switch(Device.kind)
                {
                case solar::sinkKind:
                case solar::drawerKind:
                case solar::counterKind:
                {
                    const bool Sink=Device.kind==solar::sinkKind;
                    const bool Drawers=Device.kind==solar::drawerKind;
                    Block(2.,0.,5.,49.,Width-5.,10.,Graphite);
                    Block(3.,0.,11.,54.,Width-1.,2.,Iron);
                    Block(29.,0.,50.,2.,Width-5.,76.,Timber);
                    for(double S:{-1.,1.})
                        Block(3.,S*(Width*.5-1.5),50.,54.,2.,76.,DoorTone);
                    // The same toe kick and setback keep a row of units aligned.
                    if(Drawers)
                    {
                        double Bottom=11.;
                        for(double H:{30.,27.,20.})
                        {
                            Block(1.,0.,Bottom+H*.5,49.,Width-4.,H-1.,Timber);
                            Block(-25.,0.,Bottom+H*.5,2.7,Width-1.2,H-.9,DoorTone);
                            Pull(-26.,0.,Bottom+H-6.5,27.,Iron);
                            Bottom+=H;
                        }
                    }
                    else for(double S:{-1.,1.})
                    {
                        const double Y=S*Width*.25,W=Width*.5-1.2;
                        Block(-25.,Y,49.5,2.7,W,76.,DoorTone);
                        Block(-26.6,Y,49.5,.65,W-9.,65.,Sink?Linen:Oat);
                        Pull(-27.,Y,80.,W*.54,Iron);
                    }
                    if(Sink)
                    {
                        Basin(-5.,-14.,92.,38.,52.,Alloy);
                        Block(-5.,29.,92.4,39.,28.,.8,Alloy);
                        for(int K=-4;K<=4;++K) Block(-5.+K*4.,29.,93.,1.8,23.,.6,Flint);
                        // Swan-neck tap and lever.
                        Disc(21.,-14.,93.,7.,7.,2.,Iron);
                        Disc(21.,-14.,103.5,3.6,3.6,20.,Alloy);
                        for(int K=0;K<12;++K)
                        {
                            const double A=K*UE_PI/12.,C=(K+1)*UE_PI/12.;
                            Rod(10.+11.*std::cos(A),-14.,113.5+11.*std::sin(A),
                                10.+11.*std::cos(C),-14.,113.5+11.*std::sin(C),3.,Alloy);
                        }
                        Disc(-1.,-14.,111.5,4.,4.,4.5,Iron);
                        Rod(21.,-14.,99.,21.,-6.,99.,3.6,Iron);
                        Rod(21.,-6.,99.,13.,-6.,104.,1.7,Alloy);
                        Disc(21.,2.,98.,6.,6.,12.,Teal);
                        Disc(21.,2.,105.,3.,3.,2.,Brass);
                        Block(19.,2.,106.5,6.,1.9,1.4,Brass);
                    }
                    else if(Drawers) Block(0.,0.,90.,Depth,Width,4.,Porcelain);
                    else
                    {
                        Block(0.,0.,89.7,Depth,Width,3.4,Timber);
                        for(int K=0;K<10;++K)
                            Block(0.,-36.+K*8.,91.7,Depth,7.88,.6,K%3?Oak:0xa5734c);
                    }
                    break;
                }
                case solar::islandKind:
                {
                    Block(-4.,0.,5.,68.,158.,10.,Graphite);
                    Block(-3.,0.,50.5,72.,166.,81.,Timber);
                    for(double S:{-1.,1.})
                    {
                        Block(-3.,S*84.5,50.5,76.,3.,81.,Oak);
                        for(int K=0;K<3;++K)
                        {
                            Block(-40.25,S*54.,23.5+27.*K,2.5,58.,26.,Cloth);
                            Pull(-41.,S*54.,31.+27.*K,31.,Brass);
                        }
                    }
                    Block(-40.1,0.,50.5,2.5,48.,80.,Sage);
                    Pull(-41.,0.,82.,24.,Brass);
                    for(int K=-16;K<=16;++K) Block(34.,K*5.,50.,2.6,3.4,78.,Oak);
                    Block(0.,0.,92.,Depth,Width,2.,Sand);
                    Block(0.,-26.,94.,Depth,124.,2.,Porcelain);
                    Block(0.,62.,93.8,Depth,52.,1.6,Oak);
                    for(double S:{-1.,1.}) Block(S*41.,62.,94.7,1.,48.,.6,Timber);
                    break;
                }
                case solar::diningChairKind:
                {
                    for(double S:{-1.,1.}) for(double T:{-1.,1.})
                    {
                        Disc(S*23.,T*21.,.6,4.,4.,1.2,Graphite);
                        Rod(S*23.,T*21.,.8,S*18.,T*18.,44.,4.,Timber);
                    }
                    Block(0.,0.,43.,46.,47.,4.,Oak);
                    Block(-2.,0.,47.5,50.,50.,5.,Cloth);
                    Pad(-3.,0.,49.,45.,47.,6.,Cloth);
                    for(double T:{-1.,1.}) Rod(19.,T*20.,44.,24.,T*20.,89.,4.,Timber);
                    for(int K=-2;K<=2;++K)
                        Rod(19.,K*6.,48.,23.,K*6.,79.,2.8,Oak);
                    Block(24.,0.,84.,6.,48.,14.,Oak);
                    Block(20.5,0.,83.,1.8,39.,8.,Oat);
                    break;
                }
                case solar::plantKind:
                {
                    Disc(0.,0.,2.,36.,36.,4.,Timber);
                    Disc(0.,0.,18.,39.,39.,30.,Clay);
                    for(int K=0;K<4;++K) Disc(0.,0.,8.+6.*K,39.6,39.6,1.1,Oat);
                    Disc(0.,0.,33.,43.,43.,5.,Clay);
                    Disc(0.,0.,35.6,37.,37.,.9,0x60432d);
                    Rod(0.,0.,35.,0.,0.,125.,2.8,Forest);
                    for(int K=0;K<4;++K)
                    {
                        const double A=K*UE_PI*.5,Z=59.+K*9.;
                        Rod(0.,0.,Z-8.,std::cos(A)*12.,std::sin(A)*12.,Z,1.3,Forest);
                        Pad(std::cos(A)*15.,std::sin(A)*15.,Z,24.,9.,4.,0x47754f,0.,A/solar::rad);
                    }
                    // Leaves fan from the stem in a spiral. Their bases
                    // overlap the petioles and the outer tips arc upwards.
                    for(int K=0;K<15;++K)
                    {
                        const double A=K*2.399963,LeafX=std::cos(A),LeafY=std::sin(A);
                        const double Z=48.+4.8*K;
                        Rod(0.,0.,Z,LeafX*11.,LeafY*11.,Z+8.,1.45,Forest);
                        Pad(LeafX*13.,LeafY*13.,Z+11.,23.,10.,4.,K%3?0x47754f:Sage,34.,A/solar::rad,0.);
                        Pad(LeafX*14.,LeafY*14.,Z+11.7,18.,1.1,1.9,Forest,34.,A/solar::rad,0.);
                    }
                    Pad(1.,0.,131.,11.,9.,28.,0x47754f);
                    Pad(-5.,2.,126.,10.,7.,25.,Sage,12.,0.,0.);
                    break;
                }
                case solar::armchairKind:
                {
                    Feet(34.,32.,13.,7.,Timber);
                    Block(0.,0.,24.,85.,84.,24.,Cloth);
                    Block(33.,0.,57.,20.,81.,52.,Cloth);
                    Rod(35.5,-39.,80.5,35.5,39.,80.5,21.,Cloth);
                    for(double S:{-1.,1.})
                    {
                        Block(-1.,S*36.,44.,81.,16.,44.,Cloth);
                        Rod(-41.,S*36.,65.,38.,S*36.,65.,18.,Cloth);
                        Pad(-40.,S*36.,52.,10.,15.,41.,Cloth);
                        Rod(-42.,S*42.,24.,35.,S*42.,24.,1.2,Sage);
                    }
                    Block(-9.,0.,42.,64.,55.,14.,Sage);
                    Rod(-38.5,-27.,42.,-38.5,27.,42.,15.,Sage);
                    Block(19.,0.,65.,18.,55.,38.,Sage);
                    Rod(19.,-27.,81.,19.,27.,81.,19.,Sage);
                    Pad(1.,-5.,63.,19.,32.,26.,Clay,-14.,-12.,10.);
                    Pad(-8.,-3.,65.,3.,5.,4.,Oat);
                    break;
                }
                case solar::rugTableKind:
                {
                    for(double S:{-1.,1.}) for(double T:{-1.,1.})
                    {
                        Disc(S*27.,T*43.,.75,5.,5.,1.5,Graphite);
                        Rod(S*27.,T*43.,1.,S*21.,T*35.,39.,5.,Timber);
                    }
                    Block(0.,0.,14.,51.,85.,3.,Oak);
                    Stack(0.,-13.,15.5);
                    Disc(0.,0.,40.,Depth,Width,4.,Oak);
                    Disc(0.,0.,42.4,64.,108.,.8,Timber);
                    Disc(0.,0.,42.9,62.,106.,.5,Oak);
                    Block(1.,12.,44.2,32.,39.,2.2,Cloth);
                    Part(At(-1.,13.,46.),FVector(31.,36.,1.6),Linen,Turn*FRotator(0.,-9.,0.).Quaternion());
                    Disc(-4.,-25.,43.8,21.,21.,1.4,Oat);
                    Disc(-4.,-25.,48.5,10.,10.,9.,Porcelain);
                    Disc(-4.,-25.,52.8,8.6,8.6,.4,Timber);
                    Block(-4.,-19.,49.,3.,5.,4.,Porcelain);
                    break;
                }
                case solar::consoleKind:
                {
                    Feet(15.,68.,13.,5.,Graphite);
                    Block(0.,0.,14.,41.,148.,3.,Oak);
                    Block(19.,0.,37.,3.,148.,43.,Timber);
                    for(double S:{-1.,1.})
                    {
                        for(double Y:{30.,73.}) Block(-1.5,S*Y,37.,38.,3.,43.,Oak);
                        Block(-18.,51.5*S,37.,2.,40.,42.,Dark);
                        for(int K=-4;K<=4;++K) Block(-20.,51.5*S+K*4.4,37.,2.,2.7,42.,Oak);
                    }
                    Block(0.,0.,35.,40.,58.,2.,Oak);
                    Block(0.,0.,60.,Depth,Width,4.,Oak);
                    Stack(-3.,0.,15.5);
                    Block(-2.,0.,42.,34.,50.,12.,Graphite);
                    Front(-19.1,17.,42.,2.,3.4,Alloy);
                    Block(-19.3,-7.,42.,1.2,18.,2.4,Iron);
                    for(int K=0;K<5;++K) Block(-19.1,-19.+K*1.6,39.,1.,.7,1.3,Iron);
                    break;
                }
                case solar::sideboardKind:
                {
                    Feet(17.,62.,16.,5.,Iron);
                    Block(2.,0.,51.,41.,141.,71.,Timber);
                    Block(0.,0.,88.,Depth,Width,4.,Oak);
                    // Recessed cane panels with a solid oak frame.
                    for(double S:{-1.,1.})
                    {
                        const double Y=S*47.;
                        Block(-19.4,Y,50.5,2.8,45.,67.,Oak);
                        Block(-21.,Y,50.5,.9,36.,56.,Oat);
                        for(int J=-4;J<=4;++J) Block(-21.7,Y+J*3.9,50.5,.75,.9,55.6,Timber);
                        for(int J=-6;J<=6;++J) Block(-22.,Y,50.5+J*4.,.55,36.,.8,Oak);
                        Front(-22.,Y-S*20.,65.,3.8,1.7,Brass);
                    }
                    for(int K=0;K<3;++K)
                    {
                        Block(-19.3,0.,28.+22.5*K,2.3,47.,21.8,Cloth);
                        Pull(-20.,0.,32.+22.5*K,21.,Brass);
                    }
                    break;
                }
                case solar::coatKind:
                {
                    // Tall slatted hall stand, shoe bench, scarf and tote.
                    Block(16.,0.,91.,5.,84.,182.,Timber);
                    for(int K=-5;K<=5;++K) Block(13.,K*7.5,104.,3.,5.8,150.,Oak);
                    for(double S:{-1.,1.}) Block(-2.75,S*41.,22.,32.5,3.,44.,Oak);
                    Block(0.,0.,6.,36.,80.,3.,Oak);
                    Block(0.,0.,44.,Depth,Width,4.,Oak);
                    Block(-2.,0.,48.,29.,78.,5.,Sage);
                    Block(4.,0.,177.,32.,Width,4.,Oak);
                    for(double Y:{-21.,-9.,8.,20.})
                    {
                        Pad(0.,Y,11.5,28.,11.,8.,Dark);
                        Pad(7.,Y,16.,14.,10.,10.,Timber);
                    }
                    for(double Y:{-25.,0.,25.})
                    {
                        Front(6.,Y,152.,13.,1.6,Graphite);
                        Disc(0.,Y,156.,3.2,3.2,9.,Graphite);
                        Pad(0.,Y,161.,4.,4.,4.,Brass);
                    }
                    Block(-1.,-25.,112.,5.,17.,84.,Clay);
                    Block(-4.,-22.,125.,3.,12.,59.,Oat);
                    for(int J=0;J<4;++J) Block(-1.,-31.+J*4.,68.,3.,2.,7.,Clay);
                    for(double S:{-1.,1.}) Rod(0.,25.,156.,-3.,25.+S*12.,123.,2.5,Timber);
                    Block(-3.,25.,105.,14.,30.,37.,Linen);
                    Block(-10.,25.,105.,1.,21.,14.,Oat);
                    break;
                }
                case solar::singleBedKind:
                {
                    Feet(88.,39.,16.,7.,Timber);
                    Block(-4.5,0.,21.,Depth-9.,Width,21.,Oak);
                    Block(98.,0.,54.,9.,Width,88.,Timber);
                    for(int J=-3;J<=3;++J) Block(92.,J*13.,66.,5.,12.3,60.,Cloth);
                    Block(-4.,0.,40.,194.,92.,18.,IvoryCloth);
                    const int Quilt=Upper?0xa9bbc0:Sage;
                    Block(-26.,0.,52.,151.,84.,11.,Quilt);
                    for(double S:{-1.,1.}) Rod(-101.,S*42.,52.,49.,S*42.,52.,11.,Quilt);
                    Pad(69.,0.,56.,35.,75.,16.,IvoryCloth,6.);
                    Pad(56.,1.,63.,28.,62.,15.,Oat,12.,-4.);
                    Block(42.,0.,58.,21.,94.,5.,Linen);
                    for(double S:{-1.,1.}) Rod(-96.,S*45.5,56.,39.,S*45.5,56.,1.5,Linen);
                    Block(-65.,0.,59.,44.,96.,3.,Cloth);
                    for(int J=0;J<4;++J) Block(-82.+J*4.,0.,60.8,1.,95.6,.7,Oat);
                    for(double S:{-1.,1.}) Block(-65.,S*47.3,48.,44.,1.4,22.,Cloth);
                    break;
                }
                case solar::nightstandKind:
                {
                    Feet(17.,19.,9.,4.,Timber);
                    Block(0.,0.,10.,44.,46.,3.,Oak);
                    for(double S:{-1.,1.}) Block(0.,S*22.,31.,44.,2.,41.,Oak);
                    Block(21.,0.,31.25,2.,42.,39.5,Timber);
                    Block(-.5,0.,34.,41.,42.,2.,Oak);
                    Block(1.5,0.,22.,37.,41.,20.,Timber);
                    Block(-18.,0.,22.,2.,41.,20.,DoorTone);
                    Pull(-18.5,0.,23.,18.,Brass);
                    Stack(-3.,0.,35.);
                    Block(0.,0.,52.5,Depth,Width,3.,Oak);
                    break;
                }
                case solar::dresserKind:
                {
                    Feet(20.,49.,11.,6.,Timber);
                    Block(2.,0.,54.,47.,110.,87.,Timber);
                    Block(0.,0.,98.,Depth,Width,4.,Oak);
                    for(int K=0;K<3;++K) for(double S:{-1.,1.})
                    {
                        const double Y=27.1*S,Z=25.+K*28.;
                        Block(-22.,Y,Z,2.,53.,26.,Upper?Sage:Oak);
                        Pull(-23.,Y,Z+3.,25.,Brass);
                        Block(-23.3,Y,Z-4.5,1.,9.,3.6,Iron);
                        Block(-24.,Y,Z-4.5,.45,7.,2.3,Linen);
                    }
                    break;
                }
                case solar::vanityKind:
                {
                    Feet(19.,38.,13.,5.,Iron);
                    Block(0.,0.,14.,48.,90.,4.,Oak);
                    Block(23.,0.,99.,4.,90.,178.,Oak);
                    for(double S:{-1.,1.}) Block(-1.5,S*44.,50.,45.,2.,68.,Timber);
                    for(int K=0;K<2;++K)
                    {
                        Block(-22.,0.,33.+K*34.,3.,86.,33.,Sage);
                        Pull(-23.,0.,39.+K*34.,28.,Brass);
                    }
                    Basin(-5.,0.,88.,34.,53.,White);
                    Disc(16.,0.,89.,6.,6.,2.,Brass);
                    Disc(16.,0.,98.,4.,4.,18.,Alloy);
                    Rod(16.,0.,105.,3.,0.,105.,3.2,Alloy);
                    Disc(3.,0.,103.,3.5,3.5,4.,Brass);
                    Rod(16.,0.,107.,12.,6.,108.,1.75,Iron);
                    // Recessed mirror with frosted edges and a brass rail.
                    Block(19.,0.,144.,3.,84.,81.,Brass);
                    Block(17.,0.,144.,1.5,81.,78.,0xaac3cf);
                    for(double S:{-1.,1.}) Block(16.,S*37.,144.,1.,2.,75.,Porcelain);
                    Block(10.125,0.,106.,12.25,81.,2.,Oak);
                    for(double Y:{-33.,30.})
                    {
                        Disc(11.,Y,111.,7.,7.,8.,Porcelain);
                        Rod(11.,Y,113.,8.,Y+4.,127.,1.1,Teal);
                        Block(8.,Y+4.,127.,1.,2.,5.,White);
                    }
                    Disc(0.,35.,94.,8.,8.,12.,Teal);
                    Disc(0.,35.,101.,4.,4.,2.,Brass);
                    Block(-2.,35.,102.6,8.,2.,1.5,Brass);
                    Block(-7.,-34.,89.,13.,9.,2.,Linen);
                    Pad(-7.,-34.,91.,10.,7.,4.,Porcelain);
                    break;
                }
                case solar::showerKind:
                {
                    Block(0.,0.,4.,Depth,Width,8.,Porcelain);
                    Block(-1.,0.,8.5,80.,80.,1.,White);
                    Block(30.,0.,9.2,5.,51.,.6,Iron);
                    for(int J=-4;J<=4;++J) Block(30.,J*5.4,9.6,3.,3.8,.4,Dark);
                    Block(43.,0.,106.5,4.,90.,197.,White);
                    for(int J=-1;J<=1;++J) for(int K=0;K<6;++K)
                        Block(40.,J*29.8,24.5+32.8*K,2.,29.2,32.,(K+J)%3?0x9eb7b4:0x92aba8);
                    // The edges define clear screens without hiding the mixer
                    // or rain head behind a solid sheet of painted glass.
                    for(double S:{-1.,1.})
                    {
                        // Insert the uprights between the rails. End the
                        // returns at the tile face instead of inside a tile.
                        Block(-2.75,S*43.,10.5,83.5,3.,5.,Iron);
                        Block(-2.75,S*43.,203.,83.5,3.,3.,Alloy);
                        for(double X:{-43.,37.5}) Block(X,S*43.,107.25,3.,3.,188.5,Alloy);
                        Block(-41.1,S*42.,107.25,.8,1.,188.5,0xaac3cf);
                    }
                    Block(-43.,0.,203.,3.,83.,3.,Alloy);
                    Block(-43.,0.,10.5,3.,83.,5.,Iron);
                    Block(-43.,-4.,107.25,2.,2.,188.5,Alloy);
                    Block(-43.,6.,107.25,2.,2.,188.5,Iron);
                    for(double Z:{101.,126.}) Block(-41.,6.,Z,5.,2.,2.,Iron);
                    Disc(-39.,6.,113.5,2.4,2.4,27.,Alloy);
                    for(double Y:{-10.,10.}) Front(35.,Y,101.,10.,3.,Iron);
                    Rod(30.,-18.,101.,30.,18.,101.,6.2,Alloy);
                    Rod(32.,0.,101.,32.,0.,194.,2.8,Iron);
                    Rod(32.,0.,194.,-1.,0.,194.,3.,Alloy);
                    Disc(-1.,0.,190.,3.8,3.8,9.,Iron);
                    Disc(-1.,0.,186.,28.,28.,2.,Alloy);
                    Disc(-1.,0.,184.7,26.,26.,1.,Iron);
                    Rod(29.,14.,99.,29.,11.,65.,1.5,Iron);
                    Rod(29.,11.,65.,29.,18.,57.,1.5,Iron);
                    Rod(29.,18.,57.,29.,25.,65.,1.5,Iron);
                    Rod(29.,25.,65.,29.,25.,132.,1.5,Iron);
                    Rod(29.,25.,132.,29.,25.,151.,3.2,Alloy);
                    Front(29.,25.,153.,4.,6.,Iron);
                    Front(27.,25.,153.,1.,5.,Alloy);
                    break;
                }
                case solar::bathKind:
                {
                    // A continuous oval surround with a lower, visible tub
                    // floor and a separate return lip along both ends.
                    Block(0.,0.,4.,60.,137.,8.,Iron);
                    constexpr double TubEnd=46.245;
                    Block(0.,0.,12.,73.,TubEnd*2.-.5,11.,Porcelain);
                    constexpr int PiecesPerEnd=14;
                    for(double S:{-1.,1.})
                    {
                        Disc(0.,TubEnd*S,12.,73.,73.,11.,Porcelain);
                        Block(S*36.,0.,30.,6.,TubEnd*2.,44.,White);
                        Block(S*36.,0.,54.,8.,TubEnd*2.,4.,Porcelain);
                        for(int J=0;J<PiecesPerEnd;++J)
                        {
                            const double A=S*UE_PI*(J+.5)/PiecesPerEnd;
                            const double X=36.*std::cos(A),Y=TubEnd*S+36.*std::sin(A);
                            const auto Rotation=Turn*FRotator(0.,A/solar::rad,0.).Quaternion();
                            Part(At(X,Y,30.),FVector(6.,8.92,44.),White,Rotation);
                            Part(At(X,Y,54.),FVector(7.,8.98,4.),Porcelain,Rotation);
                        }
                    }
                    Disc(0.,-58.,18.,8.,8.,1.,Iron);
                    Disc(0.,-58.,18.7,6.,6.,.6,Alloy);
                    for(double Y:{-9.,9.}) Disc(35.,Y,60.,6.,6.,8.,Iron);
                    Rod(35.,-12.,63.,35.,12.,63.,6.,Alloy);
                    Rod(35.,0.,62.,22.,0.,62.,4.,Alloy);
                    Disc(22.,0.,60.,4.,4.,5.,Iron);
                    break;
                }
                case solar::wcKind:
                {
                    Disc(-3.,0.,3.,42.,31.,6.,White);
                    Disc(-2.,0.,15.,36.,29.,21.,Porcelain);
                    Block(23.,0.,22.,21.,30.,44.,White);
                    Pad(-9.,0.,30.,53.,44.,26.,Porcelain);
                    Disc(-9.,0.,37.,54.,44.,7.,Porcelain);
                    Block(24.,0.,62.,21.,41.,39.,White);
                    Block(24.,0.,82.,24.,Width,3.,Porcelain);
                    Disc(23.,0.,84.5,6.,9.,2.,Alloy);
                    Block(23.,0.,85.7,5.,.65,.6,Iron);
                    for(double S:{-1.,1.}) Block(12.,S*10.,42.5,6.,4.,4.,Alloy);
                    Disc(-11.,0.,41.5,49.,42.,2.,Iron);
                    Disc(-11.,0.,43.,49.,42.,2.,White);
                    Disc(-11.,0.,44.2,46.,39.,1.5,Porcelain);
                    Disc(-12.,0.,45.,31.,25.,.6,0x93a7aa);
                    Disc(-12.,0.,45.5,26.,20.,.65,0x758d96);
                    break;
                }
                }
