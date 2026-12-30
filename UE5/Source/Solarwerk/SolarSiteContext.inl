// The same centimetre projection and clip rectangle are used for every
// plot, including those only partly visible in a comparison column.
auto Context=[&](bool Foreground)
{
    const double BackRoad=B.rearLane();
    const bool DoublePlot=B.homeStyle==2;
    const auto KerbTone=Blend(Paving,Outline,Technical?.50f:.26f);
    if(!Foreground)
    {
        // SolarNature::Street and the rear access lane. Float the two
        // footways along the kerbs, leaving the level delivery crossing.
        auto StreetBand=[&](double AcrossTown,double HalfRoad,float HalfSpan,FLinearColor SurfaceTone)
        {
            Fill(Px(-HalfSpan),Py(AcrossTown+HalfRoad),2.f*HalfSpan*Scale,float(2.*HalfRoad*Scale),SurfaceTone);
        };
        StreetBand(-1230.,471.,47000.f,Paving);
        StreetBand(-1230.,325.,47000.f,Road);
        for(double Sign:{-1.,1.})
        {
            const double Kerb=-1230.+Sign*325.;
            StreetBand(Kerb,7.,47000.f,KerbTone);
            if(Scale>.12f && !Small && Py(Kerb+146.)<D && Py(Kerb-146.)>T)
                for(int Slab=-44;Slab<=44;++Slab)
                {
                    const float JointX=Px(99.*Slab);
                    if(JointX>=L && JointX<=R)
                        Stroke(JointX,Py(Kerb),JointX,Py(Kerb+Sign*146.),.7f,Blend(Paving,KerbTone,.46f));
                }
        }
        if(!B.emptyLot)
        {
            StreetBand(BackRoad,162.,4565.f,KerbTone);
            StreetBand(BackRoad,152.,4565.f,Blend(Road,Paving,.33f));
        }
        return;
    }
    const auto RoofPen=Blend(Outline,Paper,Technical?.30f:.50f);
    const auto RoofSlate=Blend(Road,Outline,.19f);
    const auto RoofTile=Blend(Clay,Paper,.27f);
    const float PenWidth=Small?.8f:1.3f;
    // House dimensions include the overhang. Only fixed plots have a
    // paved front walk. Moving a house must leave its old parcel clear.
    auto MapHouse=[&](double Along,double Across,double HalfRun,double HalfGable,bool SlateRoof,bool FixedPlot)
    {
        const float West=Px(Across-HalfGable),East=Px(Across+HalfGable);
        if(East<L || West>R) return;
        const float North=Py(Along+HalfRun),South=Py(Along-HalfRun),RidgeY=Py(Along);
        if(FixedPlot)
        {
            const double Access=Along<0.?-1703.:Along>BackRoad?BackRoad+162.:-759.;
            const float DoorY=Along<0.?North:South;
            const float GateY=Py(Access);
            Fill(Px(Across+213.),std::min(DoorY,GateY),148.f*Scale,std::abs(DoorY-GateY),Paving);
            if(!Technical && Along<BackRoad)
                Fill(Px(Across-460.),Py(Access+(Along<0.?-64.:64.))-17.f*Scale,577.f*Scale,34.f*Scale,LeafLight);
        }
        if(South<T || North>D) return;
        const auto RoofSurface=Technical?Paper:SlateRoof?RoofSlate:RoofTile;
        Fill(West,North,East-West,South-North,RoofPen);
        Fill(West+PenWidth,North+PenWidth,East-West-2*PenWidth,South-North-2*PenWidth,RoofSurface);
        if(!Technical)
            Fill(West+PenWidth,North+PenWidth,East-West-2*PenWidth,RidgeY-North-PenWidth,Blend(RoofSurface,Paper,.21f));
        Fill(West,RidgeY-PenWidth*.5f,East-West,PenWidth,RoofPen);
        if(!Small && East-West>65.f)
        {
            const float Cap=(East-West)*.075f,CapX=West+(East-West)*.22f,CapY=RidgeY+(Along<0.?.08f:-.16f)*(South-North);
            Fill(CapX,CapY,Cap,Cap,Technical?RoofPen:Wood);
            Fill(CapX+.24f*Cap,CapY+.24f*Cap,.52f*Cap,.52f*Cap,Paper);
        }
    };
    if(!B.emptyLot)
    {
        auto VillageHouse=[&](double Along,double Across,bool SlateRoof)
        {
            MapHouse(Along,Across,411.,505.,SlateRoof,true);
        };
        VillageHouse(-2660.,-3560.,false);
        VillageHouse(-2515.,3750.,false);
        VillageHouse(618.,-3820.,true);
        if(!DoublePlot) VillageHouse(243.,3880.,false);
        if(!B.customEnvironment)
        {
            VillageHouse(-2475.,-1720.,true);
            VillageHouse(-2590.,-58.,false);
            VillageHouse(-2750.,1690.,true);
            VillageHouse(352.,-2065.,true);
            VillageHouse(564.,DoublePlot?2820.:2090.,false);
        }
        // SolarNature::Neighbourhood positions the rear row after planting
        // the hedges. Replay its stream once per street layout, not per
        // frame. Each thicket draws one phase and four values per fan.
        struct FBackPlots
        {
            double Position[5]{},Offset[5]{};
            FBackPlots(bool Paired,bool Edited)
            {
                FRandomStream Plots(6703);
                auto Skip=[&](int Samples){ for(int Draw=0;Draw<Samples;++Draw) Plots.GetUnsignedInt(); };
                constexpr int ThicketDraws=1+4*7;
                auto PlotPlants=[&](int Type)
                {
                    Skip((9+Type)*(ThicketDraws+2));
                    if(Type==0 || Type==2) Skip(7*(ThicketDraws+1));
                };
                PlotPlants(0);
                if(!Edited) { PlotPlants(1); PlotPlants(3); PlotPlants(2); }
                PlotPlants(1); PlotPlants(3);
                if(!Edited) { PlotPlants(0); PlotPlants(2); }
                if(!Paired) PlotPlants(1);
                for(int ParcelIndex=0;ParcelIndex<5;++ParcelIndex)
                {
                    Offset[ParcelIndex]=Plots.FRandRange(-122.f,122.f);
                    Position[ParcelIndex]=Plots.FRandRange(2900.f,3245.f);
                    Skip(15*(ThicketDraws+2));
                }
            }
        };
        static const FBackPlots RearPlots[2][2]={{{false,false},{false,true}},{{true,false},{true,true}}};
        const auto& RowPlots=RearPlots[int(DoublePlot)][int(B.customEnvironment)];
        int FixedIndex=0;
        for(int Lot=-2;Lot<=2;++Lot)
            if(!(Lot==0 && B.park()) && !(B.customEnvironment && std::abs(Lot)<=1))
            {
                VillageHouse(RowPlots.Position[FixedIndex]+B.rearOffset(),1810.*Lot+RowPlots.Offset[FixedIndex],Lot>=0);
                ++FixedIndex;
            }
    }
    for(int Parcel=0;Parcel<B.items;++Parcel)
    {
        const auto& Building=B.decor[Parcel];
        if(Building.item==solar::Item::House)
            MapHouse(Building.at.u,Building.at.v,Building.depth(),Building.width(),Building.variant%2!=0,false);
    }

    auto MapTree=[&](double Along,double Across,double RadiusCm,bool Conifer=false,int Species=0)
    {
        const float TrunkX=Px(Across),TrunkY=Py(Along),Crown=float(RadiusCm*Scale);
        if(Crown<1.f || TrunkX+Crown<L || TrunkX-Crown>R || TrunkY+Crown<T || TrunkY-Crown>D) return;
        const auto TreeInk=Technical?RoofPen:Conifer?Blend(Leaf,Outline,.28f):Leaf;
        Disc(TrunkX,TrunkY,Crown,TreeInk);
        if(Crown<3.f) return;
        if(Technical)
        {
            Disc(TrunkX,TrunkY,Crown-PenWidth,Paper);
            if(Crown>7.f)
            {
                const float Mark=Crown*(Conifer?.58f:.21f);
                Stroke(TrunkX-Mark,TrunkY,TrunkX+Mark,TrunkY,PenWidth,TreeInk);
                Stroke(TrunkX,TrunkY-Mark,TrunkX,TrunkY+Mark,PenWidth,TreeInk);
            }
            return;
        }
        const auto Buds=Conifer?Leaf:Species==3?Blend(LeafLight,Clay,.36f):LeafLight;
        Disc(TrunkX-Crown*.13f,TrunkY-Crown*.11f,Crown*.77f,Blend(TreeInk,Buds,.66f));
        if(Crown>9.f && !Small)
        {
            Disc(TrunkX+Crown*.37f,TrunkY-Crown*.19f,Crown*.43f,Blend(TreeInk,Buds,.43f));
            Disc(TrunkX-Crown*.32f,TrunkY-Crown*.32f,Crown*.40f,Buds);
            if(Conifer) Disc(TrunkX,TrunkY,.21f*Crown,LeafLight);
        }
    };
    if(!B.emptyLot)
    {
        auto GardenTree=[&](double Along,double Across,double Leader,bool Fir=false,int Kind=0)
        {
            MapTree(Along,Across,solar::Decor::crownRadius(Fir,Leader),Fir,Kind);
        };
        if(!B.customEnvironment)
        {
            GardenTree(1076.,-1088.,694.);
            GardenTree(1460.,-1415.,513.,true);
            if(!DoublePlot) GardenTree(1276.,1165.,627.,false,3);
            GardenTree(-404.,DoublePlot?2115.:1365.,543.);
            GardenTree(-2125.,-875.,633.);
            GardenTree(-3201.,720.,748.,true);
            GardenTree(3649.+B.rearOffset(),-972.,900.,true);
            GardenTree(2848.+B.rearOffset(),887.,672.);
        }
        GardenTree(1247.,-2923.,801.);
        GardenTree(1344.,3547.,551.,true);
        GardenTree(-277.,-3086.,478.);
        GardenTree(-2335.,2481.,570.,false,3);
        GardenTree(-3351.,-2680.,811.);
        GardenTree(3536.+B.rearOffset(),2667.,821.);
        if(!B.park())
        {
            GardenTree(-207.,-4854.,542.); GardenTree(-413.,4854.,609.);
            GardenTree(855.,-5036.,645.); GardenTree(480.,5036.,473.);
            GardenTree(1569.,-4898.,467.); GardenTree(1385.,4898.,593.);
            GardenTree(-3364.,-4828.,613.); GardenTree(-3364.,4828.,535.);
            if(solarlook::Scene.Surroundings==1)
            {
                // Keep the kerb clearances and the draw order of the
                // seeded lime avenue in SolarNature::Surroundings.
                FRandomStream Avenue(88417);
                constexpr double Opposite[]={-3496.,-2391.,-1286.,-181.,924.,2029.,3134.,-3640.,-1575.,820.,3100.,-1853.,1240.,3488.};
                constexpr double NearSide[]={-3134.,-2029.,-924.,181.,1286.,2391.,3496.};
                auto FreeBed=[](double Proposed,const auto& Obstacles)
                {
                    for(int Attempt=0;Attempt<=15;++Attempt)
                        for(double Sign:{1.,-1.})
                        {
                            const double ProposedY=Proposed+Sign*20.*Attempt;
                            bool Available=true;
                            for(double Feature:Obstacles) if(std::abs(ProposedY-Feature)<240.) { Available=false; break; }
                            if(Available) return ProposedY;
                        }
                    return 1.e9;
                };
                for(double Slot=-4275.;Slot<=4275.;Slot+=950.)
                {
                    const double OppY=FreeBed(Slot+Avenue.FRandRange(-45.f,45.f),Opposite);
                    if(OppY<1.e9 && (OppY<=-1950. || OppY>=1560.))
                    {
                        const double Leader=Avenue.FRandRange(1380.f,1620.f);
                        GardenTree(-1490.+Avenue.FRandRange(-8.f,8.f),OppY,Leader);
                    }
                    const double NearY=FreeBed(Slot+475.+Avenue.FRandRange(-45.f,45.f),NearSide);
                    if(NearY<4500. && (NearY<-1600. || NearY>(DoublePlot?2700.:1600.)))
                    {
                        const double Leader=Avenue.FRandRange(1340.f,1580.f);
                        GardenTree(-970.+Avenue.FRandRange(-8.f,8.f),NearY,Leader);
                    }
                }
                for(double Slot=-4050.;Slot<=4050.;Slot+=900.)
                {
                    const double RearY=Slot+Avenue.FRandRange(-40.f,40.f);
                    if(std::abs(RearY)<(DoublePlot?2700.:1250.) || std::abs(RearY-887.)<420.) continue;
                    const double Leader=std::abs(RearY)<1700.?Avenue.FRandRange(1120.f,1300.f):Avenue.FRandRange(1250.f,1480.f);
                    GardenTree(BackRoad-285.+Avenue.FRandRange(-15.f,15.f),RearY,Leader);
                }
            }
            else if(solarlook::Scene.Surroundings==2)
            {
                // The distant orchard rows come into view on zoom-out.
                // Each tuft consumes six draws before the next tree.
                FRandomStream Meadow(88417);
                auto AppleTree=[&](double Along,double Across,bool Close)
                {
                    GardenTree(Along,Across,Close?Meadow.FRandRange(440.f,520.f):Meadow.FRandRange(450.f,560.f));
                    for(int Draw=0;Draw<(Close?36:30);++Draw) Meadow.GetUnsignedInt();
                };
                AppleTree(-360.,-1190.,true); AppleTree(330.,-1240.,true); AppleTree(1010.,-1180.,true);
                if(!DoublePlot) { AppleTree(210.,1210.,true); AppleTree(760.,1290.,true); AppleTree(-420.,1180.,true); }
                if(Py(-3350.)<D || Py(4180.)>T)
                {
                    constexpr double Taken[][2]={{-3201.,720.},{-3351.,-2680.},{3649.,-972.},{3536.,2667.},{4208.,-1184.},{4112.,1383.}};
                    for(double OrchardRow:{-3980.,-3560.,4380.})
                        for(double Slot=-4180.;Slot<=4180.;Slot+=880.)
                        {
                            const double AppleY=Slot+(OrchardRow==-3560.?440.:0.)+Meadow.FRandRange(-60.f,60.f);
                            const double AppleX=OrchardRow+Meadow.FRandRange(-55.f,55.f);
                            if(std::abs(AppleY)>4300. || (DoublePlot && OrchardRow>0. && std::abs(AppleY)>2600.)) continue;
                            if(OrchardRow==-3980. && std::abs(std::fmod(std::abs(AppleY)+855.,1710.)-855.)<330.) continue;
                            bool Vacant=true;
                            for(const auto& Existing:Taken)
                            {
                                const double Along=Existing[0]-AppleX,Across=Existing[1]-AppleY;
                                if(Along*Along+Across*Across<=560.*560.) { Vacant=false; break; }
                            }
                            if(Vacant) AppleTree(AppleX,AppleY,false);
                        }
                }
            }
        }
    }
    // User-edited trees remain visible even on an otherwise empty lot.
    for(int Plant=0;Plant<B.items;++Plant)
    {
        const auto& Sapling=B.decor[Plant];
        if(Sapling.tree()) MapTree(Sapling.at.u,Sapling.at.v,Sapling.radius(),Sapling.item==solar::Item::Fir,Sapling.kind());
    }
};
