    // All lengths in cm. Each leaf fan grows along a branch in world space.
    void Branch(FVector Origin,FVector Tip,FVector Across,double Width,int Rgb)
    {
        const auto Along=Tip-Origin;
        if(HasLeafCards)
        {
            Part((Origin+Tip)*.5,FVector(Width,Along.Size(),1.),Rgb,
                 FRotationMatrix::MakeFromYX(Along,Across).ToQuat(),3);
            return;
        }
        // No opaque rectangles if the masked atlas has not been imported.
        for(int K=0;K<4;++K)
        {
            const double T=.16+K*.19;
            const auto Base=Origin+Along*T;
            const auto Side=Across.GetSafeNormal()*(Width*(K%2?.33:-.36)*(1.-T));
            Strip(Base,Base+Along*.26+Side,Across,Width*(1.-T)*.27,1.3,0x658047);
        }
    }

    void TreeGround(FRandomStream& R,FVector Root,double Height,double Phase,bool ShadeBed=false)
    {
        // A shallow, irregular mulch bed, kept within the manual tree footprint.
        const double Radius=FMath::Min(48.,Height*.072);
        for(int K=0;K<3;++K)
        {
            const double A=Phase+K*2.15;
            const FVector D(std::cos(A),std::sin(A),0.);
            Part(Root+D*Radius*.23+FVector::UpVector*(.05+K*.11),FVector(Radius*1.28,Radius*.94,.8),
                 0x60432d,FRotator(0.,A/solar::rad,0.).Quaternion(),1);
            // Reuse the garden hosta at the three nearest deciduous trees.
            // The smaller rosettes sit beside the buttress roots.
            if(ShadeBed && K!=1 && HasModel(98))
            {
                const double Width=Radius*R.FRandRange(.0095f,.0123f);
                Model(98,Root+D*Radius*.54+FVector::UpVector*.24,
                      FRotator(0.,A/solar::rad,0.).Quaternion(),
                      FVector(Width,Width*.95,Width*R.FRandRange(.91f,1.21f)));
            }
            else if(HasLeafCards)
                Thicket(R,Root+D*Radius*.64,Radius*R.FRandRange(.26f,.57f),Radius*.46,4);
        }
    }

    void Tree(double X,double Y,double Height,bool Fir,int Seed,double Radius=0.,double HabitHeight=0.)
    {
        using namespace solarpaint;
        FRandomStream R(Seed);
        const auto U=FVector::UpVector;
        const FVector Root(X,Y,Radius>0.?0.:-1.);
        const double Phase=R.FRand()*6.283185;
        // Each wood/crown pair has a common root pivot and a 600 cm leader.
        // Use the narrow habit in the back lane and the broad orchard form
        // in open gardens. A partial import must never leave a bare trunk.
        const bool Lane=Seed==729 || Seed==730;
        // Edited trees keep the same species and growth habit while the
        // player stretches the crown or changes just the leader height.
        const double Habit=HabitHeight>0.?HabitHeight:Height;
        const bool Upright=Lane || Habit>765. || (Seed%3==2 && Habit>590.);
        const int Wood=Fir?(Habit<650.?66:68):(Upright?64:Habit<556.?62:60);
        if(HasLeafCards && HasModel(Wood) && HasModel(Wood+1))
        {
            const auto Heading=FRotator(0.,Phase/solar::rad,0.).Quaternion();
            const double Width=Lane?.85:1.;
            FVector Scale=FVector(Width*R.FRandRange(.93f,1.04f),
                                   Width*R.FRandRange(.94f,1.05f),1.)*(Height/600.);
            if(Radius>0.){
                const auto CrownBounds=Set.WorkModels.FindChecked(Wood+1)->GetBoundingBox();
                const auto Extent=CrownBounds.GetExtent();
                Scale.X=Radius/std::max(1.,double(Extent.X));
                Scale.Y=Radius/std::max(1.,double(Extent.Y));
                Scale.Z=Height/std::max(1.,double(CrownBounds.Max.Z));
            }
            // Both meshes share a pivot and height. Changing crown spread
            // should not turn the trunk into a wider obstacle on the ground.
            FVector WoodScale=Scale;
            if(Radius>0.){
                const double Ratio=solar::Decor::crownRadius(Fir,Habit)/Radius;
                WoodScale.X*=Ratio;
                WoodScale.Y*=Ratio;
            }
            Model(Wood,Root,Heading,WoodScale,Fir?0xf9ebe3:0xf0f6ff);
            // Keep each mesh in at most two colour batches. The fruit trees
            // carry warmer new leaves and the shaded lane a cooler canopy.
            const int Crown=Fir?0xf0faff:Wood==62?0xfffadf:
                (Upright || Seed%4==0)?0xe5f5ff:0xfafff4;
            Model(Wood+1,Root,Heading,Scale,Crown);
            TreeGround(R,Root,Height,Phase,Seed==714 || Seed==716 || Seed==723);
            return;
        }
        // A tree has a persistent growth habit. Broad, low fruit trees and
        // upright maples should differ even when seen from the opposite side.
        const double Broad=.5+.5*std::sin(Seed*1.683+.53);
        const double Span=Radius>0.?Radius/Height:(Fir?.194+.031*Broad:.184+.078*Broad)*R.FRandRange(.92f,1.055f);
        const double Start=Fir?R.FRandRange(.12f,.22f):.32-.072*Broad+R.FRandRange(-.022f,.041f);
        // Keep the leader of conifers almost straight. On maples its bends
        // also move the origins of the forks, not just the crown.
        const auto Stem=[&](double F)
        {
            const double S=(Fir?.009:.048)*F;
            return Root+Height*FVector(S*std::sin(Phase+F*5.),S*std::cos(Phase-F*3.4),F);
        };
        for(int K=0;K<5;++K)
        {
            const double A=Phase+K*1.257+R.FRand()*.29;
            Beam(Stem(.044),Root+Height*FVector(.054*std::cos(A),.054*std::sin(A),-.011),Height*.016,Bark,true);
        }
        const int Tiers=Fir?11:6;
        const double Upper=Fir?.946:.858-.071*Broad;
        auto Previous=Root;
        for(int I=-2;I<Tiers;++I)
        {
            const double F=double(I)/(Tiers-1);
            const double Z=I==-2?.056:I==-1?Start*.58:Start+F*(Upper-Start);
            const auto Joint=Stem(Z);
            const auto Axial=(Joint-Previous).GetSafeNormal();
            Beam(Previous-Axial*.55,Joint+Axial*.6,Height*(I==-2?.056:.045-.041*Z),Bark,true);
            const auto Lower=Previous;
            Previous=Joint;
            if(I<0) continue;
            const int Forks=Fir?R.RandRange(4,6):R.RandRange(3,4);
            for(int J=0;J<Forks;++J)
            {
                const double A=Phase+I*2.399963+J*2.*UE_PI/Forks+R.FRandRange(-.35f,.35f);
                const FVector D(std::cos(A),std::sin(A),0.),S(-D.Y,D.X,0.);
                const double Envelope=Fir?1.-F*.89:std::sin((.203+F*.693)*UE_PI);
                const double Lobe=1.+.133*std::sin(A*3.+Phase)+.092*std::cos(A-Phase);
                const double L=Span*Envelope*Height*R.FRandRange(.81f,1.095f)*Lobe;
                const auto Base=FMath::Lerp(Joint,Lower,double(R.FRand())*.39);
                const double Rise=Fir?-.28+.38*F:.39+.19*F-.27*Broad+.16*std::cos(A*2.+F);
                const auto Elbow=Base+(D+U*Rise)*L*.56;
                const auto End=Elbow+(D+S*R.FRandRange(-.44f,.44f)+U*(Fir?.13:.86-.26*Broad))*L*.47;
                Beam(Base,Elbow,Height*(Fir?.006:.014)*(1.-.72*F),Bark,!Fir && I<3);
                Beam(Elbow,End,Height*(Fir?.003:.006)*(1.-.62*F),Bark);
                const int Shoots=Fir?3:5;
                for(int K=0;K<Shoots;++K)
                {
                    const double Sign=(K%2?1.:-1.);
                    const double T=(K+.85)/Shoots;
                    const auto Anchor=T<.56?FMath::Lerp(Base,Elbow,T/.56):FMath::Lerp(Elbow,End,(T-.56)/.44);
                    const auto Twig=Anchor+(D*.11+S*Sign*R.FRandRange(.13f,.46f)+U*(Fir?-.15:.24))*L;
                    // Above the base of a spruce the atlas already carries a
                    // woody midrib. Keep extra wood only on exposed twigs.
                    const bool Exposed=!Fir || I<3 || K==2;
                    if(Exposed) Beam(Anchor,Twig,Height*(Fir?.0019:.0029),Bark);
                    const double Size=Height*R.FRandRange(.108f,.174f)*(Fir?1.06-.697*F:1.-.14*F);
                    const double Pitch=Fir?-.40+.72*F:.03+1.24*F+R.FRand()*.64-.23*Broad;
                    const auto Axis=(D*(1.-.51*F)+S*(Sign*.43)+U*Pitch).GetSafeNormal();
                    const auto Swing=S+U*Sign*R.FRandRange(.19f,1.34f);
                    Branch(Exposed?FMath::Lerp(Anchor,Twig,.31):Anchor,Twig+Axis*Size,Swing,Size*(Fir?1.26:1.13),Fir?FirB:LeafB);
                    Branch(Twig,Twig+(Axis+U*(Fir?.43:.37)-S*Sign*.57)*Size*.83,U-S*Sign*.56,Size,Fir?FirA:LeafA);
                    if(!Fir && K%2==0 && (I!=2 || K==4))
                    {
                        const double Fall=.12+.34*F-.34*Broad+.19*std::sin(A+K);
                        Branch(Twig,Twig+(D*.31+S*Sign*.69+U*Fall)*Size,D+U*.58,Size*.85,LeafA);
                    }
                }
            }
        }
        for(int K=0;K<5;++K)
        {
            const double A=Phase+2.4*K;
            const FVector D(std::cos(A),std::sin(A),0.);
            const double Leader=(1.-Upper)*(K==0?1.:.77+.13*std::cos(Phase+K));
            Branch(Previous,Previous+Height*(U*Leader+D*(Fir?.025:.067+.061*Broad)),
                   FVector(-D.Y,D.X,.32),Height*(Fir?.063:.157),K%2?(Fir?FirA:LeafA):(Fir?FirB:LeafB));
        }
        TreeGround(R,Root,Height,Phase);
    }

    // Broadleaf thickets use the same scanned fans, with no full-detail
    // branch geometry in the distance. The bases overlap through the ground.
    void Thicket(FRandomStream& R,FVector Base,double H,double Width,int Fans,bool Conifer=false)
    {
        using namespace solarpaint;
        const double Phase=R.FRand()*6.283185;
        for(int K=0;K<Fans;++K)
        {
            const double A=Phase+K*2.39996;
            const FVector D(std::cos(A),std::sin(A),0.);
            // Short, dark outward sprays below a lighter, off-centre leader.
            // Preserve the stream length: it also positions the back houses.
            const double Spread=R.FRandRange(.07f,.36f);
            const double Reach=Width*Spread;
            const double Top=R.FRandRange(.78f,1.04f)*(1.12-.93*Spread+.095*std::cos(A-Phase));
            const double Tip=Conifer?(K==0?1.12:Top*.77):Top;
            const auto End=Base+D*Reach*(Conifer?.37:1.)+FVector::UpVector*(H*Tip);
            Branch(Base+D*Reach*.38,End,FVector(-D.Y,D.X,R.FRandRange(-.57f,.57f)),
                   Width*R.FRandRange(.66f,.98f)*(Conifer?(K==0?.46:.76):1.),
                   Conifer?(Top>.82?FirA:FirB):(Top>.84?LeafA:LeafB));
        }
    }

    void BorderPlants(double Front)
    {
        using namespace solarpaint;
        FRandomStream R(5097);
        // Irregular drifts of salvia, daisies and seed heads. Keep the whole
        // strip beyond the 700 cm limit of the playable ground surface.
        for(double Side:{-1.,1.})
        {
            Box(Front+369.,743.*Side,.1,734.,73.,2.8,0x60432d);
            for(int I=0;I<12;++I)
                Box(Front+32.+I*61.2,705.*Side,2.,60.6,6.,6.,0x8c9493);
            for(double X=Front+31.;X<Front+705.;X+=R.FRandRange(29.f,62.f))
            {
                // Repeat a species in short drifts instead of alternating
                // individual blooms. Occasional gaps expose the mulch.
                const int Kind=(int((X-Front)/106.)*3+(Side>0.?1:0))%5;
                const FVector Base(X,Side*R.FRandRange(738.f,752.f),1.2);
                const double H=R.FRandRange(22.f,48.f)+(Kind==4?16.:0.);
                Thicket(R,Base,H*.69,R.FRandRange(28.f,41.f),7);
                if(Kind==4) continue;
                const int Stems=R.RandRange(3,6);
                for(int J=0;J<Stems;++J)
                {
                    const double A=J*2.4+X;
                    const FVector D(std::cos(A),std::sin(A),0.);
                    const auto Tip=Base+D*R.FRandRange(7.f,21.f)+FVector::UpVector*(H*R.FRandRange(.79f,1.22f));
                    Beam(Base,Tip,.55,0x658047);
                    if(Kind==0)
                    {
                        Beam(Tip,Tip+FVector::UpVector*7.,.74,0x83945c);
                        continue;
                    }
                    if(Kind==1)
                    {
                        const double Size=R.FRandRange(.59f,.93f);
                        const double Nod=R.FRandRange(-23.f,26.f);
                        for(int K=0;K<4;++K)
                        {
                            const double B=A+K*UE_PI*.25;
                            Part(Tip,FVector(8.7*Size,2.3*Size,.49),White,
                                 FRotator(Nod*std::cos(B),B/solar::rad,0.).Quaternion());
                        }
                        Part(Tip+FVector(0,0,.45),FVector(2.7*Size,2.7*Size,.94),Gold,FQuat::Identity,1);
                    }
                    else
                    {
                        const auto Axis=(Tip-Base).GetSafeNormal();
                        const double L=R.FRandRange(5.1f,9.3f);
                        Beam(Tip,Tip+Axis*L,.36,0x658047);
                        for(int K=0;K<5;++K)
                        {
                            const double B=A+K*2.4;
                            const FVector Out(std::cos(B),std::sin(B),0.);
                            const double Size=1.-.104*K;
                            Part(Tip+Axis*(L*.25*K)+Out*(.92*Size),FVector(3.1*Size,1.84*Size,2.5*Size),
                                 Kind==2?0x9a769f:0xba3548,FRotator(32.,B/solar::rad,17.).Quaternion());
                        }
                    }
                }
            }
        }
    }

    bool Farmland(bool ShowVillage)
    {
        using namespace solarpaint;
        // The terrain wraps the 94 x 96 m lawn. Its continuous asphalt
        // crosses that rectangle at +.5 cm and bends away into the hills.
        // Never mix a partial import with the flat terrain fallback.
        if(HasModel(90) && HasModel(91) && HasModel(93) && HasModel(94) && HasModel(95))
        {
            for(int Id:{90,91,93})
                Model(Id,FVector::ZeroVector,FQuat::Identity);
            // Subdue the yellow in the distant tree belts, leaving fields,
            // the village and the pale mountaintops at their authored colour.
            Model(94,FVector::ZeroVector,FQuat::Identity,FVector(1.),0xe7f5ff);
            Model(95,FVector::ZeroVector,FQuat::Identity,FVector(1.),0xe3f0ff);
            if(ShowVillage) Model(92,FVector::ZeroVector,FQuat::Identity);
            return true;
        }

        // A source checkout may not have imported hills.json yet.
        FRandomStream Land(20187);
        // Keep the entire placement map flat. Break up the meadow beyond
        // the last gardens with long adjoining plots and paired tractor runs.
        const int Crop[]={0x788851,0x727d47,0x8b925a,Lea,0x788851,Wheat,0x727d47};
        for(int Side=0;Side<4;++Side)
        {
            const auto Angle=FRotator(0.,90.*Side,0.).Quaternion();
            for(double Edge=-5040.;Edge<4870.;)
            {
                const double W=FMath::Min(5040.-Edge,double(Land.FRandRange(840.f,2310.f)));
                const double Y=Edge+W*.5;
                const int Tone=Crop[Land.RandRange(0,6)];
                Edge+=W;
                if((Side==1 || Side==3) && std::abs(Y-(Side==1?1230.:-1230.))<W*.5+490.) continue;
                const double From=Land.FRandRange(5110.f,6150.f);
                const double Length=11800.-From;
                auto Plot=[&](double Offset,double Width,double Top,int Tint)
                {
                    Part(Angle.RotateVector(FVector(From+Length*.5,Y+Offset,Top-1.6)),
                         FVector(Length,Width,3.2),Tint,Angle);
                };
                Plot(0.,W-75.,1.,Tone);
                Plot(-W*.5+16.,29.,2.8,Lea);
                if(Tone!=Lea && Tone!=0x727d47)
                    for(double Line=-W*.5+375.;Line<W*.5-130.;Line+=690.)
                        for(double Wheel:{-71.,71.}) Plot(Line+Wheel,24.,2.2,0x727d47);
            }
        }

        if(!HasLeafCards) return false;
        for(int I=0;I<46;++I)
        {
            const double A=(I+Land.FRandRange(-.4f,.4f))*2.*UE_PI/46.;
            const FVector D(std::cos(A),std::sin(A),0.),S(-D.Y,D.X,0.);
            const double Radius=Land.FRandRange(7330.f,15300.f);
            const double H=Land.FRandRange(447.f,1121.f);
            for(int J=-2;J<=2;++J)
            {
                const auto Foot=D*(Radius+H*Land.FRandRange(-.4f,.4f))+S*(J*H*.56);
                if(std::abs(Foot.X+1230.)<.6*H+485.) continue;
                Thicket(Land,Foot,H*Land.FRandRange(.74f,1.19f),H*.91,5,(I+J)%7==0);
            }
        }
        return false;
    }

    void Street(bool CountryRoad,bool Planted)
    {
        using namespace solarpaint;
        FRandomStream Wear(21668);
        FRandomStream Gravel(24108);
        // The delivery truck follows X=-1230. A dropped crossing on the
        // house side keeps the pallet's approach level with the carriageway.
        if(!CountryRoad) Box(-1230.,0.,-2.,650.,94000.,5.,0x565960);
        // The two utility trenches match the darker asphalt in MakeHills.
        // Millimetre-high sealant follows only part of each cut. Keep the
        // unloading zone clear and stop at the edge of the granite channel.
        auto Joint=[&](FVector Start,FVector End,int Count,double Width)
        {
            const auto Axis=(End-Start).GetSafeNormal();
            const FVector Sideways(-Axis.Y,Axis.X,0.);
            auto Previous=Start;
            for(int K=1;K<=Count;++K)
            {
                const double T=double(K)/Count;
                const auto Next=FMath::Lerp(Start,End,T)+Sideways*(K==Count?0.:Wear.FRandRange(-1.6f,1.6f));
                Strip(Previous-Axis*.23,Next,Sideways,Width*(1.15-.63*T),.18,0x414345);
                Previous=Next;
            }
        };
        if(CountryRoad)
        {
            Joint(FVector(-1513.,-1748.,.54),FVector(-1196.,-1747.,.54),10,1.65);
            Joint(FVector(-941.,-1860.,.54),FVector(-1158.,-1861.,.54),8,1.25);
            Joint(FVector(-1516.,2431.,.54),FVector(-1041.,2430.,.54),13,1.47);
            Joint(FVector(-941.,2537.,.54),FVector(-1106.,2535.,.54),6,1.37);
        }
        for(double Side:{-1.,1.})
        {
            const double Edge=-1230.+Side*325.;
            for(double Sign:{-1.,1.})
            {
                if(!CountryRoad)
                {
                    Box(Edge+Side*73.,Sign*25702.75,1.5,146.,42594.5,9.,0xa59f93);
                    continue;
                }
                // The pavement gives way to a drained grass shoulder. It
                // must not run under the curving lane beyond the village.
                for(int I=0;I<4;++I)
                {
                    constexpr double Pitch=(4800.-4405.5)/4.;
                    const double X=Edge+Side*73.;
                    const double Y=4405.5+Pitch*I;
                    const double H=I<2?6.:6.-3.*(I-2);
                    const double End=I<2?6.:H-3.;
                    Strip(FVector(X,Sign*Y,H-4.),FVector(X,Sign*(Y+Pitch-.54),End-4.),
                          FVector::ForwardVector,146.,8.,I%2?0xa59f93:0xaba9a4);
                }
            }
            // Slabs on a continuous bed. The two transition stones slope
            // down to the dropped kerb without a step at either end.
            Box(Edge+Side*77.,0.,-1.6,134.,8811.,4.,0x6a6b69);
            for(int J=-44;J<=44;++J)
            {
                const double Y=99.*J;
                const bool Low=Side>0. && std::abs(J)<7;
                const bool Ramp=Side>0. && std::abs(J)==7;
                auto Slab=[&](double Offset,double Width,double High,int Tint)
                {
                    const double X=Edge+Side*Offset;
                    const double A=(Low || (Ramp && J>0))?.84:High;
                    const double C=(Low || (Ramp && J<0))?.84:High;
                    Strip(FVector(X,Y-49.2,A-4.),FVector(X,Y+49.2,C-4.),
                          FVector::ForwardVector,Width,8.,Tint);
                };
                Slab(5.,13.,7.4,Wear.RandRange(0,6)?0xbab9b1:0xafaead);
                Slab(44.8,66.,6.,Wear.RandRange(0,4)?0xaba9a4:0xa2a4a4);
                Slab(111.6,66.,6.,Wear.RandRange(0,7)?0xaba9a4:0xb9b4a9);
                for(int K=-1;K<=1;++K)
                    Box(Edge-Side*17.6,Y+33.*K,-.3,31.7,32.4,2.,Wear.RandRange(0,5)?0x6a6b69:0x8c9493);
            }
            for(int J=-3;J<=3;++J)
            {
                // Recessed slots with a central brace and a cast iron rim.
                const double X=Edge-Side*17.6,Y=J*1105.+181.*Side;
                Box(X,Y,.36,32.,54.,.96,Graphite);
                for(double D:{-1.,1.})
                {
                    Box(X+D*14.8,Y,.76,2.4,54.,.86,Iron);
                    Box(X,Y+D*25.6,.76,27.2,2.8,.86,Iron);
                }
                for(int K=-4;K<=4;++K) Box(X,Y+K*5.3,.83,27.2,2.3,.61,Dark);
                Box(X,Y,.86,1.9,48.4,.62,Iron);
                // A few washed-in leaves and gravel immediately upstream,
                // on the setts, never on a grate or the dropped crossing.
                if(!Planted || (Side>0. && J==0) || std::abs(J)>2) continue;
                const int Debris=Gravel.RandRange(3,7);
                const double Along=Gravel.FRandRange(43.f,91.f);
                for(int K=0;K<Debris;++K)
                {
                    const double U=X+Side*Gravel.FRandRange(-5.f,9.f);
                    const double V=Y+Along+Gravel.FRandRange(-11.f,31.f);
                    const double D=Gravel.FRandRange(1.7f,3.8f);
                    Part(FVector(U,V,.78),K%2?FVector(D*.72,D*1.84,.23):FVector(D*.74,D*.61,.51),
                         K%2?0x806344:0x8c9493,FRotator(0.,Gravel.FRandRange(27.f,132.f),0.).Quaternion(),K%2);
                }
            }
        }
        for(double Y:{-1853.,1240.,3488.})
        {
            // Keep the entire cover inside the asphalt, clear of the setts.
            constexpr double X=-1476.;
            // A short sealed seam from the edge of each service collar.
            const double Offset=Wear.FRandRange(-47.f,86.f);
            Joint(FVector(X+34.,Y+14.,.54),FVector(X+Wear.FRandRange(101.f,167.f),Y+Offset,.54),6,1.4);
            Part(FVector(X,Y,.4),FVector(72.,72.,.65),Iron,FQuat::Identity,1);
            Part(FVector(X,Y,.76),FVector(65.,65.,.26),Graphite,FQuat::Identity,1);
            Part(FVector(X,Y,.89),FVector(61.,61.,.26),Dark,FQuat::Identity,1);
            for(int K=0;K<12;++K)
            {
                const double A=K*UE_PI/6.;
                Part(FVector(X+25.*std::cos(A),Y+25.*std::sin(A),1.08),FVector(5.,6.,.32),
                     Graphite,FRotator(0.,K*30.,0.).Quaternion());
            }
            for(int K=-2;K<=2;++K)
                Box(X+K*7.,Y,1.08,2.,38.-K*K*3.,.36,Iron);
        }
    }

    void Neighbourhood(const solar::Build& B,bool Pair)
    {
        using namespace solarpaint;
        FRandomStream R(6703);
        // Use the same roof span and pitch as House(). No fixtures here are
        // planner objects: all leave with the neighbourhood on the H key.
        auto RoofFittings=[&](double X,double Y,double S,int Floors,int Wall,int Style)
        {
            const double Pitch=Wall==Klinker?38.:Floors==1?41.:29.;
            const double Rise=std::tan(Pitch*solar::rad);
            const double Peak=Floors*284.+411.*Rise;
            if(Style==1 || (Style==3 && S>0.))
            {
                const double V=Y+(S>0.?-308.:260.);
                const double Base=Peak-88.*Rise;
                const double Top=Peak+46.;
                const double U=X-S*88.;
                Part(FVector(U,V,Base+1.6),FVector(83./std::cos(Pitch*solar::rad),89.,4.),
                     Zinc,Tilt(S*Pitch));
                Box(U,V,(Base-41.+Top)*.5,62.,71.,Top-Base+41.,Wall==Klinker?0xe7e1d6:Klinker);
                Box(U,V,Top,73.,82.,8.,0x6a6b69);
                Box(U,V,Top+4.8,76.,85.,2.,Iron);
                for(double D:{-17.,17.})
                    Beam(FVector(U,V+D,Top+5.),FVector(U,V+D,Top+24.),23.,Dark,true);
            }
            if(Style!=2 && !(Style==1 && S<0.)) return;
            const auto Angle=Tilt(-S*Pitch);
            const int Count=Floors==2?1:2;
            for(int I=0;I<Count;++I)
            {
                const FVector Centre(X+S*181.,Y-166.+I*117.,Peak-181.*Rise);
                auto Pane=[&](double U,double Height,double Span,double Width,double Depth,int Tone)
                {
                    Part(Centre+Angle.RotateVector(FVector(U,0.,Height)),
                         FVector(Span,Width,Depth),Tone,Angle);
                };
                Pane(0.,2.8,149.,98.,4.1,Zinc);
                Pane(0.,6.,134.,85.,6.8,Dark);
                Pane(0.,9.7,120.,74.,1.4,0x405766);
                Pane(-S*61.,10.9,8.,86.,2.4,Iron);
            }
        };
        auto FrontGarden=[&](double End,double Y,double S,bool Pickets)
        {
            // The walk is at Y+213..361. End this wall before the path,
            // leaving an unobstructed view of the letterbox and front door.
            const double X=End-S*20.;
            Box(X,Y-148.,10.,22.,604.,23.,0x92979a);
            Box(X,Y-148.,22.,24.,606.,3.8,0x6a6b69);
            for(int J=0;J<=3;++J)
            {
                const double V=Y-448.+J*200.;
                Box(X,V,51.,Pickets?10.:18.,Pickets?10.:18.,76.,Pickets?Timber:0xbab9b1);
                Box(X,V,90.,Pickets?12.:22.,Pickets?12.:22.,4.,Pickets?Iron:0x6a6b69);
                if(J==3) continue;
                for(double Z:{37.,71.})
                    Box(X,V+100.,Z,4.7,198.,7.,Pickets?Timber:Iron);
                if(Pickets)
                    for(int K=0;K<12;++K)
                        Box(X+S*4.,V+12.+K*16.,54.,3.6,9.,56.,K%4?Timber:0xa5734c);
            }
        };
        // Plot setbacks, entrances and plantings vary independently. Keep the
        // pavement, the doorway and the walk between them clear of shrubs.
        auto Plot=[&](double X,double Y,int Floors,int Wall,int Roof,int Style)
        {
            House(X,Y,Floors,Wall,Roof);
            const double S=X<0.?1.:-1.;
            const double End=X<0.?-1703.:-759.;
            const double Start=X+S*375.;
            const double Length=std::abs(End-Start);
            const int Pavers=int(Length/61.)+1;
            const double L=Length/Pavers;
            for(int I=0;I<Pavers;++I)
                Box(Start+S*(I+.5)*L,Y+287.,-.7,L-.74,148.,5.6,I%3?0xaba9a4:0xa2a4a4);
            RoofFittings(X,Y,S,Floors,Wall,Style);
            if(Style==3 || Style==1 || (Style==2 && S<0.))
                FrontGarden(End,Y,S,Style==2 || (Style==1 && S>0. && Floors==1));
            const double Gate=End-S*75.;
            for(int K=0;K<9+Style;++K)
            {
                const double Wave=std::cos(.94*K+Y*.018);
                const double V=Y+117.-K*63.+6.*Wave;
                const double H=(Style==1?124.:83.)*R.FRandRange(.76f,1.14f)*(.92+.21*Wave);
                Thicket(R,FVector(Gate+R.FRandRange(-17.f,17.f),V,-2.),H,103.+12.*Wave,7);
            }
            if(Style!=2)
            {
                // A freestanding postbox beside the walk.
                for(double D:{-17.,17.}) Box(Gate,Y+421.+D,54.,4.,4.,111.,Iron);
                Box(Gate,Y+421.,102.,20.,47.,42.,Dark);
                Box(Gate+S*10.8,Y+421.,113.,2.,39.,4.,Zinc);
                Box(Gate+S*10.7,Y+421.,98.,2.,17.,5.,White);
            }
            if(Style==1 || Style==3)
            {
                // Recessed bin bay against the side of the house.
                Box(Start-S*86.,Y-547.,.1,172.,109.,3.6,0x8c9493);
                if(Style==1 && S<0.)
                {
                    // A side path from the existing front walk to the bins
                    // at the last garden. Keep the low gable window clear.
                    for(int K=0;K<10;++K)
                        Box(Start+S*98.,Y-547.+K*80.,.1,80.,79.3,3.6,K%3?0x92979a:0xa2a4a4);
                    Box(Start+S*29.,Y-547.,.1,57.4,79.3,3.6,0x92979a);
                }
                for(int I=0;I<2;++I)
                {
                    const double BinX=Start-S*(46.+I*71.);
                    Box(BinX,Y-541.,54.,55.,62.,88.,Dark);
                    Box(BinX,Y-541.,99.,58.,66.,6.,I?Blue:Shutter);
                    Beam(FVector(BinX-29.,Y-517.,12.),FVector(BinX+29.,Y-517.,12.),20.,Rubber,true);
                }
            }
            else
            {
                Box(Start+S*62.,Y-182.,1.,88.,380.,4.,0x60432d);
                for(int I=0;I<7;++I)
                    Thicket(R,FVector(Start+S*62.,Y-349.+55.*I,2.),R.FRandRange(38.f,87.f),79.,7);
            }
        };
        Plot(-2660.,-3560.,2,0xe7e1d6,Brick,0);
        // In the live neighbourhood these parcels belong to Build::decor.
        // Leave no old roof, flower box or wood pile behind after a drag.
        if(!B.customEnvironment){
            Plot(-2475.,-1720.,1,Klinker,Slate,1);
            Plot(-2590.,-58.,2,0xefe6d4,0x94452e,3);
            Plot(-2750.,1690.,1,0xecd9cd,Slate,2);
        }
        Plot(-2515.,3750.,2,Klinker,Brick,1);
        Plot(618.,-3820.,1,0xe7e1d6,Slate,3);
        if(!B.customEnvironment){
            Plot(352.,-2065.,2,0xefe6d4,Slate,0);
            Plot(564.,Pair?2820.:2090.,1,Klinker,0xb05d43,2);
        }
        if(!Pair) Plot(243.,3880.,2,0xe9ded2,Brick,1);

        // Window boxes on the two ground-floor sills opposite the van.
        // Each flower head has a stem. Local variation must not change any
        // of the existing tree positions or the driveways behind the plot.
        FRandomStream Flowers(89023);
        if(!B.customEnvironment && HasModel(98))
            for(double Y:{-345.,-58.})
            {
                constexpr double X=-2194.;
                Box(X,Y,94.,21.,128.,12.,Timber);
                Box(X,Y,100.,23.,131.,3.,0xa5734c);
                Box(X,Y,101.4,17.,124.,1.2,0x60432d);
                for(double D:{-41.,41.})
                {
                    Box(X-6.,Y+D,87.,35.,3.,2.6,Iron);
                    Box(X+11.,Y+D,94.,2.3,3.,16.,Iron);
                }
                for(int K=-2;K<=2;++K)
                {
                    const FVector Root(X,Y+K*24.6,101.7);
                    Model(98,Root,FRotator(0.,K*127.,0.).Quaternion(),
                          FVector(.37,.45,Flowers.FRandRange(.39f,.53f)));
                    for(int J=0;J<2;++J)
                    {
                        const FVector Stem=Root+FVector(Flowers.FRandRange(1.f,12.f),
                            J?6.:-5.,Flowers.FRandRange(12.f,20.f));
                        Beam(Root,Stem,.46,0x658047);
                        const int Petal=K==1 && J?White:0xba3548;
                        Ellipsoid(Stem,FVector(5.4,6.1,4.1),Petal);
                        Ellipsoid(Stem+FVector(2.,2.3,1.4),FVector(4.2,5.1,3.8),Petal);
                    }
                }
            }

        // A ventilated log store against the windowless half of the south
        // gable. Its shed roof pitches away from the brick wall.
        if(!B.customEnvironment){
            const double X=718.,Y=(Pair?2820.:2090.)-527.;
            Box(X,Y,9.,196.,51.,16.,Timber);
            for(double Sign:{-1.,1.})
            {
                const double Post=X+Sign*94.;
                Box(Post,Y-21.,55.,9.,9.,112.,Timber);
                Box(Post,Y+21.,58.5,9.,9.,119.,Timber);
                Strip(FVector(Post,Y-25.,107.),FVector(Post,Y+25.,115.4),
                      FVector::ForwardVector,9.,8.,Timber);
            }
            for(int I=0;I<5;++I)
                for(int J=0;J<10-I%2;++J)
                {
                    if(I==4 && J>=7) continue;
                    const double U=X-80.+J*17.8+(I%2)*8.9;
                    const double V=Y-Flowers.FRandRange(18.f,24.f);
                    const double Z=26.+I*15.3;
                    const double D=Flowers.FRandRange(16.1f,17.6f);
                    Beam(FVector(U,V,Z),FVector(U,Y+21.,Z),D,Bark,true);
                    Beam(FVector(U,V-.47,Z),FVector(U,V+.18,Z),D-1.6,(I+J)%4?0xa5734c:Timber,true);
                }
            Strip(FVector(X,Y-34.,111.),FVector(X,Y+32.,122.),FVector::ForwardVector,208.,6.,Dark);
        }

        // A low boundary behind the bike breaks up the view through both
        // gardens. Stop it inside the far plot, well behind the letterbox.
        FRandomStream Beds(43821);
        for(double Z:{31.,69.}) Box(-2494.,614.,Z,824.,6.,8.,Timber);
        for(int I=0;I<=4;++I)
            Box(-2082.-I*206.,614.,40.,9.,9.,83.,Timber);
        for(int I=0;I<8;++I)
        {
            if(I==3 || I==6) continue;
            const auto P=FVector(-2099.-I*108.,656.+Beds.FRandRange(-13.f,13.f),-1.);
            Thicket(Beds,P,Beds.FRandRange(82.f,143.f),171.,6);
        }
        if(!Pair)
            for(int K=0;K<12;++K)
            {
                if(K==5 || K==6 || K==10) continue;
                const auto P=FVector(-617.+K*104.,3041.+Beds.FRandRange(-25.f,25.f),-1.);
                Thicket(Beds,P,K<5?Beds.FRandRange(71.f,124.f):Beds.FRandRange(49.f,87.f),145.,6);
            }

        // A city bike at the house opposite the delivery bay. Its paving
        // meets the side of the front walk, leaving the gate and walk clear.
        {
            for(int I=0;I<4;++I)
                for(int J=0;J<3;++J)
                    Box(-2142.+60.*I,330.+54.*J,-.7,59.3,53.3,5.6,(I+J)%3?0xaba9a4:0xa2a4a4);
            const auto Heading=FRotator(0.,13.,0.).Quaternion();
            const auto Across=Heading.RotateVector(FVector::RightVector);
            auto Bike=[&](double X,double Z,double D=0.)
            {
                return FVector(-2052.,395.,2.1)+Heading.RotateVector(FVector(X,D-Z*.104,Z));
            };
            const auto Rear=Bike(-54.,34.),Front=Bike(54.,34.);
            for(double Hub:{-54.,54.})
            {
                auto RimPoint=[&](int K,double Radius)
                {
                    const double A=K*UE_PI/12.;
                    return Bike(Hub+Radius*std::cos(A),34.+Radius*std::sin(A));
                };
                Beam(Bike(Hub,34.,-5.),Bike(Hub,34.,5.),4.6,Zinc,true);
                for(int K=0;K<24;++K)
                {
                    Strip(RimPoint(K,31.8),RimPoint(K+1,31.8),Across,4.5,4.6,Rubber);
                    Strip(RimPoint(K,28.9),RimPoint(K+1,28.9),Across,3.8,1.8,Alloy);
                    if(K%2==0) Beam(Bike(Hub,34.,K%4?3.:-3.),RimPoint(K,29.),.4,Zinc);
                    if(K>=1 && K<=(Hub<0.?11:8))
                        Strip(RimPoint(K,36.),RimPoint(K+1,36.),Across,5.7,1.,Dark);
                }
            }
            const auto Seat=Bike(-25.,76.),Crank=Bike(-10.,28.),Head=Bike(34.,81.);
            Beam(Seat,Crank,4.1,Blue,true);
            Beam(Crank,Bike(40.,61.),4.9,Blue,true);
            Beam(Seat,Head,3.6,Blue,true);
            Beam(Bike(40.,61.),Head,5.,Blue,true);
            Beam(Seat,Bike(-29.,89.),3.,Zinc,true);
            Part(Bike(-28.,90.),FVector(25.,14.,6.),Rubber,Heading,2);
            Beam(Head,Bike(31.,94.),3.,Zinc,true);
            Beam(Bike(31.,94.),Bike(40.,97.),3.,Dark,true);
            for(double D:{-1.,1.})
            {
                Beam(Rear+Across*(D*4.),Seat+Across*(D*3.),2.1,Blue,true);
                Beam(Seat+Across*(D*3.),Seat,2.1,Blue,true);
                Beam(Rear+Across*(D*4.),Crank+Across*(D*4.),2.4,Blue,true);
                Beam(Front+Across*(D*4.),Bike(37.,68.,D*4.),3.1,Blue,true);
                Beam(Bike(37.,68.,D*4.),Bike(37.,68.),3.1,Blue,true);
                Beam(Bike(40.,97.),Bike(35.,101.,D*19.),2.3,Alloy,true);
                Beam(Bike(35.,101.,D*19.),Bike(31.,102.,D*30.),3.5,Rubber,true);
                Beam(Bike(-54.,34.,D*5.),Bike(-67.,73.,D*6.),1.4,Iron);
                Beam(Bike(-54.,34.,D*5.),Bike(-37.,73.,D*6.),1.4,Iron);
                Beam(Bike(-10.,28.,D*7.),Bike(-10.+D*12.,28.+D*11.,D*7.),2.2,Iron);
                Part(Bike(-10.+D*12.,28.+D*11.,D*12.),FVector(7.,11.,2.7),Rubber,Heading);
            }
            Beam(Bike(-10.,28.,-8.),Bike(-10.,28.,8.),5.,Iron,true);
            Beam(Bike(-10.,28.,-7.),Bike(-10.,28.,-5.),18.,Dark,true);
            Strip(Bike(-54.,34.,-6.),Bike(-10.,28.,-6.),Across,3.,9.,Dark);
            Beam(Bike(-27.,30.,-4.),Bike(-40.,0.,-23.),1.9,Iron,true);
            Part(Bike(-55.,74.),FVector(41.,15.,2.3),Iron,Heading);
            Part(Bike(-76.,73.),FVector(3.,8.,5.),0xba3548,Heading);
            Beam(Bike(36.,74.),Bike(43.,74.),2.,Iron);
            Part(Bike(45.,74.),FVector(9.,7.,7.),Dark,Heading,2);
            Beam(Bike(48.,74.),Bike(50.,74.),5.,White,true);
        }

        // A second lane serves the gardens facing away from the through road.
        const double Lane=B.fence()?2130.:2050.;
        Box(Lane,0.,-1.,324.,9130.,2.8,0x6a6b69);
        for(double Side:{-1.,1.})
            Box(Lane+Side*157.,0.,-.8,10.,9130.,3.2,0x8c9493);
        // Both house layouts join the same gravel farm track at X=20.9 m.
        // Its centre is grass. Only the two worn wheel bands continue.
        for(double Side:{-1.,1.})
            for(double Track:{-82.,82.})
                Strip(FVector(Lane+Track,Side*4565.,-1.2),FVector(2090.+Track,Side*4800.,-2.45),
                      FVector::ForwardVector,78.,3.,0xa59f93);
        for(int I=-2;I<=2;++I)
        {
            if((!I && B.park()) || (B.customEnvironment && I>=-1 && I<=1)) continue;
            const double Y=I*1810.+R.FRandRange(-122.f,122.f);
            const double X=R.FRandRange(2900.f,3245.f);
            House(X,Y,I==1 || I==-2?1:2,I%2?0xecd9cd:Klinker,I<0?Brick:Slate);
            const double Gap=X-375.-Lane-162.;
            const int Slabs=int(Gap/70.)+1;
            const double Pitch=Gap/Slabs;
            for(int K=0;K<Slabs;++K)
                Box(Lane+162.+(K+.5)*Pitch,Y+287.,-.7,Pitch-.7,136.,4.,K%3?0xa2a4a4:0x92979a);
            if(I==-1 || I==2)
            {
                // Modest perennial borders at the two exposed façades.
                // Keep the walk and the sight line along the lane open.
                Box(X-457.,Y-193.,.1,91.,371.,2.6,0x60432d);
                for(int K=0;K<6;++K)
                    Thicket(Beds,FVector(X-457.,Y-346.+K*62.,1.),
                            Beds.FRandRange(43.f,77.f),94.,6);
                for(int K=0;K<7;++K)
                {
                    if(K==2 || K==3) continue;
                    const auto P=FVector(Lane+244.+K*113.,Y+625.+Beds.FRandRange(-21.f,21.f),-1.);
                    Thicket(Beds,P,Beds.FRandRange(54.f,115.f),151.,6);
                }
            }
            for(int K=0;K<15;++K)
            {
                const double Arc=std::sin(.81*K+1.85*I);
                Thicket(R,FVector(Lane+298.+110.*K,Y-728.+R.FRandRange(-27.f,27.f)+29.*Arc,-1.),
                        R.FRandRange(94.f,188.f)*(.88+.31*Arc),173.+17.*Arc,7);
            }
        }

        // Separate groups of fruit trees, tall maples and narrow evergreens.
        // Leave the near camera arc in front of the worksite open.
        if(!B.customEnvironment){
            Tree(1076.,-1088.,694.,false,714);
            Tree(1460.,-1415.,513.,true,715);
            if(!Pair) Tree(1276.,1165.,627.,false,716);
            Tree(-404.,Pair?2115.:1365.,543.,false,723);
            Tree(-2125.,-875.,633.,false,724);
            Tree(-3201.,720.,748.,true,725);
            Tree(3649.,-972.,900.,true,728);
            Tree(2848.,887.,672.,false,729);
        }
        Tree(1247.,-2923.,801.,false,720);
        Tree(1344.,3547.,551.,true,721);
        Tree(-277.,-3086.,478.,false,722);
        Tree(-2335.,2481.,570.,false,726);
        Tree(-3351.,-2680.,811.,false,727);
        Tree(3536.,2667.,821.,false,730);
        for(int I=0;I<3;++I)
        {
            const double X=I==1?-791.:-1661.,Y=I==0?-2734.:I==1?3321.:1450.;
            const double S=I==1?-1.:1.;
            Beam(FVector(X,Y,5.),FVector(X,Y,69.),16.,Iron,true);
            Beam(FVector(X,Y,6.),FVector(X,Y,11.),20.,Dark,true);
            Box(X+S*7.7,Y,42.,1.6,7.,30.,Dark);
            Box(X+S*8.6,Y,42.,.6,5.8,28.,Zinc);
            Beam(FVector(X,Y,0.),FVector(X,Y,475.),11.,Iron,true);
            Beam(FVector(X,Y,473.),FVector(X+S*62.,Y,499.),7.,Iron,true);
            Box(X+S*79.,Y,499.,64.,29.,9.,Dark);
            Box(X+S*81.,Y,494.,52.,23.,3.,White);
            for(double D:{-1.,1.}) Box(X+S*81.,Y+D*11.9,493.,53.,2.,4.,Iron);
        }
    }

    void Lawns(const solar::Build& B)
    {
        using namespace solarpaint;
        // The base meadow ends at -1 cm. Use its existing close colour
        // variant like alternate mower passes. Keep all lawn detail in the
        // placement area below z=0 so feet, ballast and cables stay clear.
        FRandomStream Turf(4527);
        auto Cut=[&](double Start,double End,double Left,double Right,double Pitch)
        {
            for(double Y=Left+Pitch*.5;Y<Right-Pitch*.5;Y+=Pitch*2.)
            {
                const double Width=Pitch*Turf.FRandRange(.94f,1.04f);
                const double Head=Turf.FRandRange(3.f,26.f);
                const double Tail=Turf.FRandRange(5.f,34.f);
                Box((Start+Head+End-Tail)*.5,Y,-1.23,End-Start-Head-Tail,Width,1.22,0x727d47);
            }
        };
        if(!B.roof()) Cut(-744.,B.fence()?1100.:B.balcony()?471.:B.house().front-26.,-696.,696.,91.);
        Cut(-722.,754.,-1450.,-801.,114.);
        Cut(-723.,B.homeStyle==2?-41.:1051.,802.,1413.,83.);
        Cut(-2110.,-1721.,-745.,725.,80.);

        auto Rosette=[&](FVector Base,bool Wild,int Count)
        {
            for(int J=0;J<Count;++J)
            {
                const double A=Turf.FRand()*2.*UE_PI;
                const FVector D(std::cos(A),std::sin(A),0.);
                const auto P0=Base+D*Turf.FRandRange(2.f,26.f);
                const double H=Wild?Turf.FRandRange(9.f,28.f):.69;
                const auto Tip=P0+D*Turf.FRandRange(5.f,12.f)+FVector::UpVector*H;
                if(HasLeafCards)
                    Branch(P0,Tip,FVector(-D.Y,D.X,0.),Wild?19.:14.,J%3?LeafB:LeafA);
                if(!Wild || J%3) continue;
                Beam(P0,Tip,.47,0x658047);
                for(int Petal=0;Petal<3;++Petal)
                    Part(Tip,FVector(5.2,1.8,.57),White,FRotator(7.,A/solar::rad+60.*Petal,0.).Quaternion());
                Part(Tip+FVector(0,0,.56),FVector(2.,2.,.96),Gold,FQuat::Identity,1);
            }
        };
        if(!B.roof() && HasLeafCards)
        {
            // Sparse prostrate clover at lawn edges. The stepping stones
            // and the line followed by the unloading trolley stay clean.
            for(int J=0;J<23;++J)
            {
                const double Y=J%3?Turf.FRandRange(137.f,647.f):Turf.FRandRange(-421.f,-342.f);
                const double X=Turf.FRandRange(-686.f,236.f);
                if(!B.fence() && !B.balcony() && X<-362. && X>-619.) continue;
                Rosette(FVector(X,Y,-.83),false,5);
            }
        }
        // Less closely cut grass outside the private plot: a few drifts
        // near the footpath and under trees rather than a continuous hedge.
        for(double Side:{-1.,1.})
        {
            for(int J=0;J<10;++J)
            {
                const double X=Turf.FRandRange(-655.f,B.homeStyle==2 && Side>0.?-96.f:764.f);
                const double Y=Side*Turf.FRandRange(852.f,1048.f);
                const FVector Root(X,Y,-1.);
                Rosette(Root,true,6);
                if(J%3==0)
                    Thicket(Turf,Root+FVector(26.,Side*24.,0.),Turf.FRandRange(33.f,72.f),91.,6);
            }
            for(int J=0;J<5;++J)
                Rosette(FVector(-1890.+J*32.,Side*(504.+Turf.FRandRange(0.f,106.f)),-1.),true,5);
        }
        // The small front gardens and the broad rear lawns are mown in
        // different directions to the farm tracks beyond the last gate.
        if(B.homeStyle!=2) Cut(-666.,-138.,2752.,4252.,106.);
        Cut(2324.,2831.,2932.,4449.,138.);
        Cut(2324.,2831.,-2242.,-1140.,112.);
    }

    // Only dress the margins outside the editable 14 m installation strip.
    // These are scenery, so removing the neighbourhood removes them as well.
    void PlantedVerges(const solar::Build& B,double Front)
    {
        if(!HasModel(96) || !HasModel(97) || !HasModel(98)) return;
        using namespace solarpaint;
        FRandomStream D(6542);
        auto Plant=[&](int Id,double X,double Y,double Origin,double Width,double Height)
        {
            const double K=D.FRandRange(.88f,1.04f);
            Model(Id,FVector(X,Y,Origin),FRotator(0.,D.FRandRange(0.f,359.f),0.).Quaternion(),
                  FVector(Width,Width*K,Height),0xffffff);
        };
        for(double Side:{-1.,1.})
        {
            // Stagger the low hosta leaves in front of the taller plumes.
            // The imported hydrangea has a 46 cm radial reach at full size.
            for(int I=0;I<4;++I)
            {
                const double X=Front+91.+I*183.+D.FRandRange(-18.f,17.f);
                const bool Flower=I!=(Side>0.?2:1);
                Plant(Flower?96:97,X,Side*751.,1.36,D.FRandRange(.61f,.73f),D.FRandRange(.73f,1.08f));
                Plant(98,X+D.FRandRange(29.f,46.f),Side*734.,1.36,D.FRandRange(.56f,.82f),D.FRandRange(.52f,.87f));
                if(Flower || I==1)
                    Plant(97,X-D.FRandRange(25.f,48.f),Side*741.,1.36,.63,D.FRandRange(.45f,.79f));
            }

            // Taller stands of dry grass frame the ends of the road. The
            // middle section is open for the van and folding tail lift.
            for(double Edge:{-1747.,-717.})
            {
                // Spend the dense grass meshes near the viewer. The distant
                // verge needs just two silhouettes per side of the road.
                for(int J=0;J<2;++J)
                    Plant(97,Edge+D.FRandRange(-9.f,9.f),Side*(4394.+J*274.+D.FRandRange(-22.f,22.f)),
                        -.85,D.FRandRange(.73f,1.09f),D.FRandRange(.64f,1.05f));
            }
            // Small reflective markers on the transition into the fields.
            for(double Edge:{-1650.,-805.})
            {
                const double Y=Side*4690.;
                Box(Edge,Y,45.,12.,8.,94.,0xe9e5d7);
                Box(Edge,Y,73.,12.7,8.5,26.,0x19232a);
                Box(Edge,Y-4.5*Side,74.,5.8,1.,17.,0xc3bb99);
                Box(Edge,Y,95.,12.,8.,6.,0xe9e5d7);
            }
        }
        // Underplant the opposite windows. Keep the delivery entrance,
        // dropped kerb, letterbox and bicycle walk free.
        for(int I=0;I<8;++I)
            Plant(I%3==1?96:98,-2146.+D.FRandRange(-7.f,7.f),-426.+I*72.,-.92,
                D.FRandRange(.74f,.99f),D.FRandRange(.79f,1.11f));
        for(int I=0;I<5;++I)
            Plant(I%2?97:98,-1771.+D.FRandRange(-4.f,7.f),-672.+I*45.,-.92,.74,D.FRandRange(.54f,.96f));
        // Continue the planting behind the avenue tree visible across the
        // loading bay, stopping short of the bin recess and neighbour's gate.
        for(int I=0;I<5;++I)
        {
            const double X=-2267.+I*58.;
            const double Y=-908.+D.FRandRange(-43.f,36.f);
            Plant(I%2?98:97,X,Y,-.94,D.FRandRange(.74f,.99f),D.FRandRange(.53f,.95f));
            if(I<3) Thicket(D,FVector(X-87.,Y+22.,-1.),D.FRandRange(59.f,112.f),144.,7);
        }
        // A low understorey under the two near maples. Keep the whole bed
        // behind the fence, clear of the shared half of the duplex.
        for(double Side:{-1.,1.})
        {
            if(Side>0. && B.homeStyle==2) continue;
            const double X=Side>0.?1276.:1076.;
            const double Y=Side>0.?1165.:-1088.;
            for(int I=0;I<6;++I)
            {
                const double A=2.4*I+Side;
                const double Radius=D.FRandRange(59.f,126.f);
                Plant(I%3?98:97,X+Radius*std::cos(A),Y+Radius*std::sin(A),-.94,
                      D.FRandRange(.77f,1.14f),D.FRandRange(.56f,1.04f));
            }
            if(Side<0.) continue;
            for(int I=0;I<6;++I)
                Plant(I%4?97:96,220.+I*118.+D.FRandRange(-21.f,21.f),D.FRandRange(853.f,891.f),
                      -.92,D.FRandRange(.86f,1.03f),D.FRandRange(.73f,1.04f));
        }
    }

    // Broad orchard trees and broken hedges at the last gardens. The
    // transverse lane terminates here. Keep both approaches to it open.
    void OrchardEnds()
    {
        using namespace solarpaint;
        FRandomStream D(249485);
        for(double Side:{-1.,1.})
        {
            const bool West=Side<0.;
            const double Gate=West?491.:838.;
            auto Foot=[&](double X)
            {
                return FVector(X,Side*(4598.+X*(West?.029:.061)), -1.);
            };
            for(int I=0;I<12;++I)
            {
                const double X=-544.+I*204.;
                const auto A=Foot(X);
                const auto B=Foot(X+204.);
                if(std::abs(X-Gate)<152.) continue;
                const auto Lean=FVector(D.FRandRange(-4.f,4.f),D.FRandRange(-2.f,2.f),D.FRandRange(93.f,111.f));
                Beam(A,A+Lean,8.6,Timber,true);
                if(I<11 && std::abs(X+204.-Gate)>=152.)
                {
                    for(double Lift:{42.,79.})
                        Beam(A+FVector(0,0,Lift),B+FVector(0,0,Lift),2.1,Timber);
                }
                // Vary the hedge gaps so paths and distant open pasture read
                // through the trees as the camera moves.
                if(I==11 || (West?I==1:I==9)) continue;
                for(int J=0;J<3;++J)
                {
                    const double At=X+J*58.+D.FRandRange(-10.f,10.f);
                    const auto P=Foot(At)+FVector(0.,-Side*D.FRandRange(45.f,82.f),0.);
                    const double H=I%4==0?D.FRandRange(142.f,208.f):D.FRandRange(49.f,135.f);
                    Thicket(D,P,H,136.,7);
                    if(J==1 && I%3==0 && HasModel(97))
                        Model(97,P-FVector(0.,Side*72.,0.),FRotator(0.,At*.34,0.).Quaternion(),
                            FVector(1.48,1.66,1.43),0xf3dfac);
                }
            }
            // Set the trunks in the level margin, below the first field rise.
            Tree(West?-207.:-413.,Side*4854.,West?542.:609.,false,West?739:734);
            Tree(West?855.:480.,Side*5036.,West?645.:473.,false,West?740:735);
            Tree(West?1569.:1385.,Side*4898.,West?467.:593.,false,West?741:736);
            for(double X:{-2049.,-3080.})
            {
                for(int I=0;I<7;++I)
                    Thicket(D,FVector(X-I*97.,Side*4516.+D.FRandRange(-37.f,37.f),-1.),
                        D.FRandRange(91.f,180.f),183.,7);
            }
            Tree(-3364.,Side*4828.,West?613.:535.,false,West?742:737);
        }

        // Between the last garden and the baked woodland use only existing
        // masked fans. Leave broad openings over the fields, rather than a
        // ring of identical high-detail trees at the edge of the flat lawn.
        if(!HasLeafCards) return;
        FRandomStream Margin(51134);
        for(double Side:{-1.,1.})
            for(int I=-2;I<=2;++I)
            {
                const double X=Side*Margin.FRandRange(4140.f,4320.f);
                const double Y=I*1710.+Margin.FRandRange(-290.f,290.f);
                const int Count=Margin.RandRange(4,7);
                for(int J=0;J<Count;++J)
                {
                    const double F=double(J)/(Count-1);
                    const double H=(.51+.49*std::sin(F*UE_PI))*Margin.FRandRange(176.f,317.f);
                    const auto P=FVector(X+Margin.FRandRange(-91.f,91.f),Y+(F-.5)*Count*132.,-1.);
                    Thicket(Margin,P,H,H*.72+61.,6);
                    if(J%2==0)
                        Thicket(Margin,P+FVector(-Side*118.,42.,0.),H*.48,135.,4);
                }
            }
    }

    void Landscape(const solar::Build& B)
    {
        using namespace solarpaint;
        const bool CountryRoad=Farmland(!B.emptyLot);
        Box(0.,0.,-13.,CountryRoad?9400.:110000.,CountryRoad?9600.:110000.,24.,0x6a854e);
        Street(CountryRoad,!B.emptyLot && !B.park());
        const bool Pair=B.homeStyle==2;
        const auto Facade=B.house();
        const double FenceX=B.fence()?345.:-708.;
        const double Rear=B.fence()?Facade.back+38.:1521.;
        if(!B.emptyLot)
        {
            Neighbourhood(B,Pair);
            if(!B.park())
            {
                BorderPlants(FenceX);
                PlantedVerges(B,FenceX);
                Lawns(B);
                OrchardEnds();
            }
        }

        // The narrow privacy fences belong to the player's plot. In a duplex
        // stop the shared run before the second half's front wall.
        FRandomStream R(5021);
        for(double Side:{-1.,1.})
        {
            const double Y=789.*Side;
            const double Stop=Side>0. && Pair?Facade.front-53.:Rear;
            const int Bays=FMath::Max(1,int((Stop-FenceX)/222.9+.5));
            const double Width=(Stop-FenceX)/Bays;
            const double High=Side>0.?113.:126.;
            for(double Z:{29.,94.})
                Box((Stop+FenceX)*.5,Y+Side*6.,Z,Stop-FenceX,8.,12.,Timber);
            for(int I=0;I<=Bays;++I)
            {
                const double X=FenceX+Width*I;
                Box(X,Y,High*.5,13.,13.,High+6.,Timber);
                Box(X,Y,High+4.,14.,14.,3.,Iron);
                if(I==Bays) break;
                const int Slats=11;
                const double Pitch=(Width-13.)/Slats;
                for(int J=0;J<Slats;++J)
                {
                    const double H=High+R.FRandRange(-1.3f,1.3f);
                    Box(X+6.5+(J+.5)*Pitch,Y,H*.5-1.,Pitch-1.6,5.,H+1.,
                        R.RandRange(0,8)?Timber:0xa5734c);
                }
            }
            if(B.emptyLot) continue;
            for(int I=0;I<52;++I)
            {
                const double X=R.FRandRange(float(FenceX+24.),float(Stop-15.));
                const double Against=R.FRandRange(724.f,765.f)*Side;
                const double Height=R.FRandRange(5.f,22.f);
                for(int J=0;J<3;++J)
                {
                    const FVector Root(X+R.FRandRange(-8.f,8.f),Against+R.FRandRange(-6.f,6.f),-1.);
                    const double A=X*.17+2.4*J+R.FRandRange(-.42f,.42f);
                    const FVector Lean(std::cos(A),std::sin(A),0.);
                    const FVector Across(-Lean.Y,Lean.X,0.);
                    const double L=R.FRandRange(4.f,11.f);
                    const double H=Height*R.FRandRange(.59f,1.3f);
                    const auto Tip=Root+Lean*L+FVector::UpVector*H;
                    if(H<15.)
                    {
                        Strip(Root,Tip,Across,.71,.13,J?0x658047:0x83945c);
                        continue;
                    }
                    const auto Bend=Root+Lean*(L*.27)+FVector::UpVector*(H*.72);
                    Strip(Root,Bend,Across,.82,.13,0x658047);
                    Strip(Bend,Tip,Across,.47,.12,J?0x658047:0x83945c);
                }
            }
        }
    }
