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

    // A few uneven outer limbs per tree, attached to real branch sections
    // rather than a second overlapping canopy. Positions below are the last
    // full rings of selected scaffolds in MakeTrees (local centimetres).
    void OuterShoots(int Wood,int Seed,FVector Root,FQuat Heading,FVector WoodScale,FVector Scale,double Radius)
    {
        using namespace solarpaint;
        static const FVector Joints[][8]={
            {{76.97,70.43,224.43},{-109.74,-39.54,274.74},{65.68,-111.47,300.58},{-2.86,87.89,288.56},
             {118.35,3.82,352.8},{-113.57,33.36,370.3},{-60.77,-44.57,451.17},{51.35,44.12,487.95}},
            {{173.9,-21.39,238.11},{-153.43,69.24,279.92},{-68.39,-112.21,306.84},{10.45,149.26,273.36},
             {88.36,-109.48,364.43},{-106.37,-42.85,393.09},{135.68,7.57,429.64},{-.9,132.37,458.03}},
            {{5.18,66.01,260.27},{-65.54,-38.78,295.17},{82.45,-24.07,315.28},{-70.37,74.75,340.94},
             {7.33,-76.53,352.02},{75.1,40.3,381.63},{-75.71,-4.16,414.},{38.98,-59.87,450.71}},
            {{54.82,-76.37,98.48},{16.08,69.05,146.35},{43.68,-67.86,175.08},{14.69,66.78,219.73},
             {-49.72,-34.84,262.85},{27.71,55.04,311.46},{-32.51,-40.86,333.8},{29.28,-31.49,383.71}},
            {{64.91,-69.65,168.57},{-2.06,57.46,218.04},{-81.76,58.13,214.77},{34.28,44.13,273.63},
             {-83.17,14.62,309.33},{48.53,-19.24,325.47},{11.31,-43.24,387.92},{-30.61,35.22,448.67}}
        };
        const auto Up=FVector::UpVector;
        const bool Spruce=Wood>=66;
        FRandomStream R(Seed^51357);
        const double Side=R.FRand()<.5f?-1.:1.;
        for(const auto& Local:Joints[(Wood-60)/2])
        {
            const auto Offset=Heading.RotateVector(Local*WoodScale);
            const auto Start=Root+Offset;
            const auto Out=FVector(Offset.X,Offset.Y,0.).GetSafeNormal();
            const auto Across=FVector::CrossProduct(Up,Out);
            const double Roll=Side*R.FRandRange(-.49f,.93f);
            const double Level=Local.Z/600.;
            const double Habit=Spruce?144.-108.*Level:Wood==64?89.:Wood==62?131.:106.;
            double Length=Habit*std::min(Scale.X,Scale.Y)*R.FRandRange(.65f,1.14f);
            // A resized crown may be narrower than the parent branch.
            // Include the furthest leaf corner when limiting each shoot.
            const double ZRoom=std::min(Offset.Z,600.*Scale.Z-Offset.Z);
            Length=std::min(Length,ZRoom*.69);
            if(Radius>0.) Length=std::min(Length,(Radius-std::hypot(Offset.X,Offset.Y))*.69);
            if(Length<18.) continue;
            const double Rise=Spruce?-.54+.76*Level:Level-.54+(Wood==62?-.19:.03);
            const auto Bend=Start+(Out+Across*Roll+Up*Rise).GetSafeNormal()*(.29*Length);
            const auto End=Bend+(Out+Across*(Roll*.45)+Up*(Rise+.44)).GetSafeNormal()*(.34*Length);
            Beam(Start,Bend,Length*.014,Bark);
            Beam(Bend,End,Length*.008,Bark);
            // Short lateral fans roll away from the stem. Combs hang from
            // older spruce boughs, while maple tips turn toward the light.
            for(int I=0;I<7;++I)
            {
                const double Sign=I%2?Side:-Side;
                const double T=(I+1)/7.;
                const auto Bud=T<.45?FMath::Lerp(Start,Bend,T/.45):FMath::Lerp(Bend,End,(T-.45)/.55);
                const double Lift=Rise+(Spruce?-.53:.21)+R.FRandRange(-.46f,.49f)+T*.41;
                const auto Axis=(Out*(.36+T*.58)+Across*(Sign*(1.-T*.73)+Roll*.32)+Up*Lift).GetSafeNormal();
                const auto Twist=Across+Up*(Sign*R.FRandRange(.24f,1.69f));
                const double Reach=Length*R.FRandRange(.37f,.63f);
                if(Spruce)
                {
                    Branch(Bud,Bud+Axis*Reach,Twist,Reach*1.09,I<4?FirB:FirA);
                    continue;
                }
                // Narrow terminal shoots droop across the upright growth.
                // Root the second fork at the same bud and rotate its face
                // about the first shoot, keeping both silhouettes legible
                // from below and from the neighbouring roof.
                const auto Face=FVector::CrossProduct(Axis,Twist).GetSafeNormal();
                Branch(Bud,Bud+Axis*(Reach*.92),Twist,Reach*.69,I<3 || I==5?LeafB:LeafA);
                if(I==1 || I==4 || I==6)
                {
                    const auto Split=(Axis*.6+Across*(Sign*.51)-Up*(.31+.3*T)).GetSafeNormal();
                    Branch(Bud,Bud+Split*(Reach*.72),Face+Twist*.17,Reach*.49,I==1?LeafA:LeafB);
                }
            }
        }
    }

    // The local atlas has separate crown and timber meshes. Reuse its
    // seasonal leaf sprays, but grow the scaffolds in the measured crown:
    // a low, continuous skirt on a beech, separate lobes on a forked oak.
    bool WoodlandTree(FVector Root,double Height,double Radius,int Kind,double Phase,FRandomStream& R)
    {
        using namespace solarpaint;
        const bool Beech=Kind==solar::Decor::beechKind;
        const bool Close=Root.X*Root.X+Root.Y*Root.Y<3100.*3100.;
        const int Foliage=Beech?(Close?115:65):63;
        if(!HasLeafCards || !HasModel(Foliage)) return false;
        const auto Bounds=Set.WorkModels.FindChecked(Foliage)->GetBoundingBox();
        const auto Extent=Bounds.GetExtent();
        if(Extent.X<1. || Extent.Y<1. || Extent.Z<1.) return false;
        const auto U=FVector::UpVector;
        const double Bottom=1.-2.*solar::Decor::crownHalfHeight(Kind);
        auto Spray=[&](FVector Offset,double Spread,double Low,double High,double Azimuth,int Tint)
        {
            // Centre on the foliage, not the trunk pivot. Even an off-axis
            // crown then ends at the height shown in the editor.
            const auto Heading=FRotator(0.,Azimuth/solar::rad,0.).Quaternion();
            const FVector Scale(Radius*Spread/Extent.X,Radius*Spread/Extent.Y,
                                Height*(High-Low)*.5/Extent.Z);
            const auto Mid=Root+Offset+U*(Height*(High+Low)*.5);
            Model(Foliage,Mid-Heading.RotateVector(Bounds.GetCenter()*Scale),Heading,Scale,Tint);
        };
        // The stump stays inside the same 10 cm radius when only the
        // spread of the crown is edited. Beech bark is smooth and pale.
        const int StemTone=Beech?0x8c9493:Bark;
        const double Thick=std::clamp(Height*(Beech?.025:.034),8.,2.*solar::energy::trunkRadiusCm);
        const FVector Lean(std::cos(Phase),std::sin(Phase),0.);
        const auto Heel=Root+U*(Height*.105);
        const auto Split=Root+Lean*(Thick*(Beech?.11:.32))+U*(Height*(Beech?.21:.255));
        Beam(Root,Heel,Thick,StemTone,true);
        Beam(Heel-U*.5,Split,Thick*.88,StemTone,true);
        const auto Bend=Split+U*(Height*.26)-Lean*(Radius*(Beech?.025:.115));
        const auto Leader=Root+U*(Height*.84)+Lean*(Radius*(Beech?.04:.12));
        Beam(Split,Bend,Thick*(Beech?.76:.64),StemTone,true);
        Beam(Bend,Leader,Thick*.38,StemTone,true);
        if(Beech) Spray(FVector::ZeroVector,1.,Bottom,1.,Phase,0xd8f2ff);
        else Spray(Lean*(Radius*.06),.72,.54,1.,Phase,0xfff0ce);
        const int Limbs=Beech?9:4;
        for(int I=0;I<Limbs;++I)
        {
            const double A=Phase+I*(Beech?2.399963:UE_PI*.5)+R.FRandRange(-.21f,.21f);
            const FVector Out(std::cos(A),std::sin(A),0.),Side(-Out.Y,Out.X,0.);
            const double T=double(I)/Limbs;
            const auto Start=FMath::Lerp(Split,Bend,Beech?T:T*.27);
            const auto Elbow=Start+(Out+Side*R.FRandRange(-.45f,.45f))*(Radius*(Beech?.30:.23))+
                             U*(Height*(Beech?.058:.103));
            const auto Fork=Root+Out*(Radius*(Beech?.57:.46))+U*(Height*(Beech?.33+.37*T:.49+.06*T));
            Beam(Start,Elbow,Thick*(Beech?.36:.58),StemTone,true);
            Beam(Elbow,Fork,Thick*(Beech?.22:.41),StemTone,true);
            for(double S:{-1.,1.})
            {
                const auto End=Fork+(Out*.14+Side*(S*.16))*Radius+U*(Height*(Beech?.072:.16));
                Beam(Fork,End,Thick*(Beech?.12:.215),StemTone,true);
                if(Close)
                    Branch(End,End+Out*(Radius*.135)+U*(Height*.066),Side+U*(S*.42),
                           std::min(Radius*.27,Height*.14),Beech?LeafB:LeafA);
            }
            if(!Beech)
                Spray(Out*(Radius*.46),.54,Bottom+(I%2)*.045,.81+.043*I,A+.36,I%2?0xf1f6d2:0xfff0ce);
        }
        TreeGround(R,Root,Height,Phase);
        return true;
    }

    void Tree(double X,double Y,double Height,bool Fir,int Seed,double Radius=0.,double HabitHeight=0.,int Kind=0)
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
        if(!Fir && (Kind==solar::Decor::beechKind || Kind==solar::Decor::oakKind) &&
           WoodlandTree(Root,Height,Radius>0.?Radius:solar::Decor::crownRadius(false,Habit),Kind,Phase,R)) return;
        const bool Upright=Lane || Habit>765. || (Seed%3==2 && Habit>590.);
        int Wood=Fir?(Habit<650.?66:68):(Upright?64:Habit<556.?62:60);
        // A chosen kind (solar::Decor::kind) has its own near and far mesh:
        // Birke, Spitzahorn, Kirsche, Linde, Apfelbaum, and the Kiefer among
        // the conifers. Until those are imported the habit above stands in.
        // Model ids fit seven bits, so the new trees use the free ids below
        // 127: Birke 122/124, Spitzahorn 30/32, Kiefer 34/36, Kirsche 38/58.
        int Far=0;
        if(Fir && Kind==1 && HasModel(34) && HasModel(35)) { Wood=34; Far=36; }
        else if(!Fir && Kind>=1 && Kind<=5)
        {
            static const int Near[]={0,122,30,38,106,108},Light[]={0,124,32,58,120,62};
            if(HasModel(Near[Kind]) && HasModel(Near[Kind]+1)) { Wood=Near[Kind]; Far=Light[Kind]; }
        }
        const bool Listed=Far!=0;
        // The plot and its direct neighbours take the finer mesh of the same
        // tree (id + 50) once it is imported: the same pivot, leader and
        // outline with twice the limbs and smaller sprays.
        const bool Close=X*X+Y*Y<3100.*3100.;
        const int Lod=Listed?(!Close && HasModel(Far) && HasModel(Far+1)?Far:Wood):
            Close && HasModel(Wood+50) && HasModel(Wood+51)?Wood+50:Wood;
        if(HasLeafCards && HasModel(Wood) && HasModel(Wood+1))
        {
            const auto Heading=FRotator(0.,Phase/solar::rad,0.).Quaternion();
            const double Width=Lane?.85:1.;
            FVector Scale=FVector(Width*R.FRandRange(.93f,1.04f),
                                   Width*R.FRandRange(.94f,1.05f),1.)*(Height/600.);
            if(Radius>0.){
                const auto CrownBounds=Set.WorkModels.FindChecked(Lod+1)->GetBoundingBox();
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
            // The birch stem is painted white per vertex and takes no tint.
            Model(Lod,Root,Heading,WoodScale,Wood==122?0xffffff:Fir?0xe5d5c9:Wood==62 || Wood==108 || Wood==38?0xf2e5d6:0xd9dfe1);
            // Keep each mesh in at most two colour batches. The fruit trees
            // carry warmer new leaves and the shaded lane a cooler canopy.
            const int Crown=Wood==122?0xf3fbd0:Wood==34?0xd9ecd8:Wood==106?0xe9f6dc:Wood==108 || Wood==38?0xfff0ce:
                Fir?(Wood==68?0xc7e4f2:0xe6f8ee):Wood==62?0xfff0ce:
                (!Listed && (Upright || Seed%4==0))?0xd8f2ff:0xffffec;
            Model(Lod+1,Root,Heading,Scale,Crown);
            // The outer orchard already has a detailed baked branch mesh.
            // Retain every editable tree's habit throughout a drag.
            if(!Listed && (Radius>0. || X*X+Y*Y<3100.*3100.))
                OuterShoots(Wood,Seed,Root,Heading,WoodScale,Scale,Radius);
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
                    Branch(Exposed?FMath::Lerp(Anchor,Twig,.31):Anchor,Twig+Axis*Size,Swing,Size*(Fir?1.26:.96+.085*std::cos(2.*A+K)),Fir?FirB:LeafB);
                    Branch(Twig,Twig+(Axis+U*(Fir?.43:.37)-S*Sign*.57)*Size*.83,U-S*Sign*.56,Size*(Fir?1.:.9),Fir?FirA:LeafA);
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
            const bool Hedge=!Conifer && Width>70. && H>51.;
            const bool Skirt=Hedge && (K==2 || K==4 || K==5);
            const double Reach=Width*(Skirt?.31+.29*Spread:Spread);
            const double Top=R.FRandRange(.78f,1.04f)*(1.12-.93*Spread+.095*std::cos(A-Phase));
            const double Tip=Conifer?(K==0?1.12:Top*.77):Skirt?Top*.61:Top;
            const auto Up=FVector::UpVector;
            const auto End=Base+D*Reach*(Conifer?.37:1.)+Up*(H*Tip);
            Branch(Base+D*Reach*.31,End,FVector(-D.Y,D.X,R.FRandRange(-.57f,.57f)),
                   Width*R.FRandRange(.66f,.98f)*(Conifer?(K==0?.46:.76):Skirt?.73:.97),
                   Conifer?(Top>.82?FirA:FirB):(Tip>.84?LeafA:LeafB));
            // Staggered lateral tips turn along the hedge. Their supporting
            // stems emerge from the dark lower sprays, breaking up the
            // regular vertical fans without another row of bushes.
            if(Hedge && K==1 && H>86. && HasLeafCards)
            {
                const auto Across=FVector(-D.Y,D.X,0.);
                const auto Twig=Base+D*(Reach*.72)+Up*(H*Tip*.56);
                const auto Bud=Twig+D*Width*.12+Across*(Width*.24)+Up*(H*.22);
                Beam(Base,Twig,std::min(H*.018,1.8),Bark);
                Branch(Twig,Bud,Across+Up*.75,Width*.48,Tip>.81?LeafA:LeafB);
            }
        }
    }

    void BorderPlants(double Front,double Offset,double Span)
    {
        using namespace solarpaint;
        FRandomStream R(5097);
        // Irregular drifts of salvia, daisies and seed heads. Keep the whole
        // strip beyond the 700 cm limit of the playable ground surface.
        for(double Side:{-1.,1.})
        {
            Box(Front+2.+Span*.5,(743.+Offset)*Side,.1,Span,73.,2.8,0x60432d);
            for(int I=0;I<12;++I)
                Box(Front+(32.+I*61.2)*Span/734.,(705.+Offset)*Side,2.,60.6*Span/734.,6.,6.,0x8c9493);
            for(double X=Front+31.;X<Front+Span-29.;X+=R.FRandRange(29.f,62.f))
            {
                // Repeat a species in short drifts instead of alternating
                // individual blooms. Occasional gaps expose the mulch.
                const int Kind=(int((X-Front)/106.)*3+(Side>0.?1:0))%5;
                const FVector Base(X,Side*(R.FRandRange(738.f,752.f)+Offset),1.2);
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
            Model(94,FVector::ZeroVector,FQuat::Identity,FVector(1.),0xe6f1ec);
            Model(95,FVector::ZeroVector,FQuat::Identity,FVector(1.),0xc8e0f1);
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

    // At the house connections the long pavement slabs give way to a
    // granite edging course flanking the continuous pedestrian path.
    void PavementEdge(double Edge,double Side,double Y,int Row)
    {
        FRandomStream Stone(70342+Row*71+int(Side)*311);
        for(double Offset:{18.,138.6})
        {
            const double X=Edge+Side*Offset;
            const int Blocks=Offset<30.?5:6;
            double Last=Y-49.2;
            for(int K=1;K<=Blocks;++K)
            {
                const double Next=K==Blocks?Y+49.2:Y-49.2+98.4*K/Blocks+Stone.FRandRange(-1.6f,1.6f);
                const int Tint=Stone.RandRange(0,4);
                Box(X,(Last+Next)*.5,2.4,11.9,Next-Last-.48,7.2,Tint==1?0x92979a:Tint==2?0xa2a4a4:0x8c9493);
                Last=Next;
            }
        }
    }

    void ServiceCabinet()
    {
        using namespace solarpaint;
        // The narrow cabinet stands at the rear edge of the opposite walk.
        // Keep clear of the garden openings, lamp posts and delivery gate.
        constexpr double X=-1678.,Y=945.;
        Box(X,Y,14.,41.,111.,18.,0x92979a);
        Box(X,Y,65.,37.,106.,88.,0xbab9b1);
        Box(X+18.6,Y,65.,1.4,102.,84.,Iron);
        for(double Sign:{-1.,1.})
        {
            const double V=Y+Sign*25.55;
            Box(X+19.89,V,65.,1.66,49.94,82.8,0xbab9b1);
            for(double H:{36.,94.})
                for(int K=0;K<3;++K)
                {
                    Box(X+20.8,V,H+K*2.7,.58,29.,1.05,Iron);
                    Box(X+21.4,V,H+K*2.7+.61,1.68,29.9,.63,0xaba9a4);
                }
            for(double H:{43.,86.}) Box(X+21.,V+Sign*23.4,H,1.65,1.86,6.,Zinc);
        }
        Box(X+21.,Y+4.9,65.,1.46,4.,13.5,Dark);
        Beam({X+21.,Y+4.9,68.},{X+22.6,Y+4.9,68.},2.4,Zinc,true);
        Box(X,Y,109.,39.4,109.,2.,Iron);
        Part(FVector(X,Y,111.4),FVector(42.,111.,3.1),0xaba9a4,Tilt(-3.));
        // Inspection covers sit inside the slabs next to the connection.
        for(int I=0;I<2;++I)
        {
            const double U=-1605.,V=891.+I*99.;
            Part(FVector(U,V,6.03),FVector(30.,30.,.37),Iron,FQuat::Identity,1);
            Part(FVector(U,V,6.26),FVector(26.,26.,.36),Dark,FQuat::Identity,1);
            for(double S:{-1.,1.}) Box(U+S*4.,V,6.51,1.3,17.,.39,Zinc);
        }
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
                // Keep the entire lowered delivery crossing and both ramps
                // at their original apron width, slope and elevation.
                const bool Edged=Planted && !Low && !Ramp && std::abs(J)<14;
                Slab(Edged?51.4:44.8,Edged?53.:66.,6.,Wear.RandRange(0,4)?0xaba9a4:0xa2a4a4);
                Slab(Edged?105.:111.6,Edged?53.:66.,6.,Wear.RandRange(0,7)?0xaba9a4:0xb9b4a9);
                if(Edged) PavementEdge(Edge,Side,Y,J);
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
        if(Planted) ServiceCabinet();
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

    // A zinc-clad shed dormer on a few fixed houses. Solve the rear
    // intersection on the actual roof slope so that the cheeks close back
    // into the tiles. The entire cap is below the existing ridge.
    void LaneDormer(double X,double Y,double Sign,int Floors,int Wall)
    {
        using namespace solarpaint;
        const double Rise=std::tan((Wall==Klinker?38.:Floors==1?41.:29.)*solar::rad);
        const double Peak=Floors*284.+411.*Rise;
        constexpr double Front=326.,Fall=.112;
        const double High=Rise>.7?139.:117.;
        const double Z=Peak-Front*Rise;
        const double Rear=Front-High/(Rise-Fall);
        const double U=X+Sign*Front;
        const auto At=[&](double Run,double Offset,double Drop)
        {
            return FVector(X+Sign*Run,Y+Offset,Z+High+(Front-Run)*Fall-Drop);
        };
        Box(X+Sign*(Rear+Front)*.5,Y,Z+High*.5-9.,Front-Rear,188.,High+15.,0x6a6b69);
        for(double Side:{-1.,1.})
        {
            Strip(At(Rear,Side*93.3,23.),At(Front,Side*93.3,23.),FVector::RightVector,3.8,46.,0x6a6b69);
            Box(U+Sign*.9,Y+Side*89.,Z+High*.5,2.4,9.,High-2.,Iron);
            Strip(At(Rear,Side*99.,2.),At(Front+12.,Side*99.,2.),FVector::RightVector,4.2,8.,Zinc);
        }
        Strip(At(Rear-5.,0.,0.),At(Front+12.,0.,0.),FVector::RightVector,197.,6.,Iron);
        for(int I=-2;I<=2;++I)
            Strip(At(Rear,I*38.,-3.64),At(Front+12.,I*38.,-3.64),FVector::RightVector,1.8,1.7,Zinc);
        Box(U+Sign*12.,Y,Z+High-3.5,4.,201.,8.4,Zinc);
        Window(U,Y,Z+High*.51,144.,High-29.,Sign>0.,true,false,false,false);
    }

    // Narrow training wires on the blank pier between the gable windows.
    // Everything moves with the wall, including the sill-level stems.
    void GableVine(double X,double Y,double Side,int Floors,int Seed)
    {
        using namespace solarpaint;
        if(!HasLeafCards) return;
        FRandomStream Vine(Seed);
        const double High=Floors==1?227.:357.;
        const double Face=Y+Side*485.;
        for(double Offset:{-31.,0.,31.})
        {
            for(double Z:{13.,High})
                Box(X+Offset,Face+Side*2.7,Z,2.4,6.1,2.4,Iron);
            Box(X+Offset,Face+Side*5.7,(High+13.)*.5,1.15,1.15,High-13.,Iron);
        }
        for(double Z=28.;Z<High;Z+=53.) Box(X,Face+Side*5.7,Z,68.,1.24,1.45,Iron);
        for(double Stem:{-1.,1.})
        {
            FVector Base(X+Stem*5.,Face+Side*7.,-.37);
            const double Height=High*Vine.FRandRange(.76f,.99f);
            const int Nodes=Floors==1?7:10;
            for(int K=1;K<=Nodes;++K)
            {
                const double T=double(K)/Nodes;
                const auto Bud=FVector(X+Stem*(19.+13.*std::sin(T*8.3+Stem)),
                    Face+Side*(7.+1.2*std::cos(T*24.)),Height*T);
                const double Girth=2.52-T*1.65;
                Strip(Base,Bud,FVector::RightVector,Girth,Girth,Bark);
                const auto Along=(Bud-Base).GetSafeNormal();
                for(double D:{-1.,1.})
                {
                    const auto Tip=Bud+FVector(D*Vine.FRandRange(11.f,22.f),Side*3.1,Vine.FRandRange(7.f,25.f));
                    Branch(Bud-Along*6.,Tip,FVector(1.,Side*.08,-D*.84),31.,K%3?LeafB:LeafA);
                }
                if(K>1 && Vine.FRand()<.44f)
                {
                    const auto Tip=Bud+FVector(Stem*8.,Side*5.5,13.);
                    Strip(Bud,Tip,FVector::RightVector,.65,.65,0x658047);
                    for(int I=0;I<3;++I)
                        Part(Tip+FVector(3.2*std::cos(I*2.4),Side*I*.3,3.2*std::sin(I*2.4)),
                             FVector(6.7,4.8,5.6),Seed%2?0xba3548:White,FRotator(I*51.,0.,0.).Quaternion());
                }
                Base=Bud;
            }
        }
    }

    void AvenueBed()
    {
        using namespace solarpaint;
        constexpr double X=-2125.,Y=-875.;
        // The curb opens toward the private garden. The steel bows face
        // the street and keep the verge plants off the footpath.
        Box(X,Y,-1.62,286.,210.,1.66,0x60432d);
        for(int I=0;I<7;++I)
            Box(X+145.,Y-90.+I*30.,1.4,9.,29.4,6.,I%3?0x92979a:0xaba9a4);
        for(double Sign:{-1.,1.})
        {
            for(int I=0;I<9;++I)
                Box(X+131.-I*30.,Y+Sign*108.,1.2,29.3,9.,5.6,I%4?0x92979a:0xaba9a4);
            const auto Corner=FVector(X+145.,Y+Sign*90.,42.);
            Beam(Corner-FVector(0,0,38.),Corner,3.6,Dark,true);
            Beam(Corner,Corner+FVector(0.,-Sign*9.,7.),3.6,Dark,true);
            Beam(Corner+FVector(0.,-Sign*9.,7.),FVector(X+145.,Y,49.),3.6,Dark,true);
            Beam(Corner-FVector(0,0,16.),FVector(X+145.,Y,26.),2.7,Dark,true);
            Beam(Corner-FVector(0,0,39.),Corner-FVector(0,0,32.),5.9,Iron,true);
        }
        Beam({X+145.,Y,4.},{X+145.,Y,49.},3.6,Dark,true);
    }

    void StreetLamp(double Y)
    {
        using namespace solarpaint;
        // The lens and the road light use the same survey point. The pole
        // sits 33 cm behind the far kerb, clear of the dropped crossing.
        constexpr double X=LaneLightX-92.;
        constexpr double Bend=LaneLightZ-36.;
        const auto Lens=FVector(LaneLightX,Y,LaneLightZ);
        const auto Up=FVector::UpVector;
        Beam({X,Y,5.},{X,Y,12.},23.,Dark,true);
        Beam({X,Y,11.},{X,Y,91.},16.,Iron,true);
        Beam({X,Y,87.},{X,Y,294.},12.4,Zinc,true);
        Beam({X,Y,293.},{X,Y,Bend+1.},9.4,Zinc,true);
        Beam({X,Y,88.},{X,Y,94.},16.6,Dark,true);
        Box(X+7.7,Y,48.,1.7,8.,37.,Dark);
        Box(X+8.6,Y,48.,.62,6.6,35.,Zinc);
        for(double Z:{33.,63.}) Box(X+9.,Y,Z,.61,1.42,1.42,Iron);

        // Four tangent sections make the sweep. Overlap the circular cuts
        // at each joint, including the short spigot into the cast housing.
        FVector Last(X,Y,Bend);
        for(int I=1;I<=4;++I)
        {
            const double A=I*UE_PI/8.;
            const auto End=FVector(X+44.*(1.-std::cos(A)),Y,Bend+44.*std::sin(A));
            const auto Along=(End-Last).GetSafeNormal();
            Beam(Last-Along,End+Along,9.3,Zinc,true);
            Last=End;
        }
        Beam(Last-FVector::ForwardVector,Last+FVector::ForwardVector*22.,9.2,Zinc,true);
        Beam(Last+FVector::ForwardVector*4.,Last+FVector::ForwardVector*19.,12.6,Iron,true);
        Part(Lens+FVector(-5.,0.,8.5),FVector(72.,39.,7.5),Dark,FQuat::Identity,1);
        Part(Lens+FVector(-7.,0.,13.),FVector(59.,32.,3.2),Iron,FQuat::Identity,1);
        Part(Lens+Up*4.,FVector(38.,35.,2.),Zinc,FQuat::Identity,1);
        Beam(Lens-Up*3.25,Lens+Up*3.25,28.,Opal,true);
        for(double Sign:{-1.,1.})
            Box(LaneLightX-21.,Y+Sign*12.,LaneLightZ+12.8,17.,3.,3.5,Dark);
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
            if(Style==2 && X<0.) LaneDormer(X,Y+228.,1.,Floors,Wall);
            if(Style==0 && X>0.) LaneDormer(X,Y-44.,-1.,Floors,Wall);
            if((Style==1 && Y<0.) || (Style==2 && X<0.) || Style==0)
                GableVine(X,Y,Y<0.?1.:-1.,Floors,int(7431.+Y));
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
        // Keep the access lane and the front paths of its neighbours beyond
        // the eaves, even when the owner extends the house past 21 metres.
        const double Lane=B.rearLane();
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
            const double X=R.FRandRange(2900.f,3245.f)+B.rearOffset();
            const int Floors=I==1 || I==-2?1:2;
            const int FacadeTone=I%2?0xecd9cd:Klinker;
            House(X,Y,Floors,FacadeTone,I<0?Brick:Slate);
            if(std::abs(I)==2) LaneDormer(X,Y+(I<0?118.:-147.),-1.,Floors,FacadeTone);
            if(I==0 || I==1) GableVine(X,Y,I==0?1.:-1.,I==1?1:2,3802+I);
            const double Gap=X-375.-Lane-162.;
            const int Slabs=int(Gap/70.)+1;
            const double Pitch=Gap/Slabs;
            for(int K=0;K<Slabs;++K)
                Box(Lane+162.+(K+.5)*Pitch,Y+287.,-.7,Pitch-.7,136.,4.,K%3?0xa2a4a4:0x92979a);
            if(I==-2 || I==0 || I==1)
            {
                // Low garden walls sit on the plot side of the farm lane.
                // Their planting leaves the front paths and doors visible.
                const double Edge=Lane+194.;
                const double End=I==1?182.:148.;
                const double Length=I==0?424.:598.;
                const double Start=Y+End-Length;
                const double Height=I==-2?37.:23.;
                Box(Edge,Start+Length*.5,Height*.5-1.,21.,Length,Height+2.,I==0?Klinker:0x92979a);
                Box(Edge,Start+Length*.5,Height+2.,24.,Length+2.,4.,0xaba9a4);
                FRandomStream Garden(45271+I*73);
                for(int J=0;J<4;++J)
                {
                    const double At=Start+J*Length/3.;
                    Box(Edge,At,(96.+Height)*.5,8.,8.,96.-Height,I==0?Iron:Timber);
                    Box(Edge,At,96.,10.,10.,3.,Iron);
                    if(J==3) continue;
                    for(double Lift:{55.,82.})
                        Box(Edge,At+Length/6.,Lift,5.,Length/3.,6.,I==0?Iron:Timber);
                    for(int K=0;K<3;++K)
                    {
                        if(Garden.RandRange(0,7)==0) continue;
                        const auto Plant=FVector(Edge+65.,At+Length*(K+.5)/9.,-1.);
                        Thicket(Garden,Plant,Garden.FRandRange(68.f,134.f),98.,6);
                    }
                }
                Box(Edge,Y+409.,51.,7.,9.,105.,Iron);
                Box(Edge,Y+409.,105.,23.,51.,41.,I==0?Dark:Shutter);
                Box(Edge-12.5,Y+409.,114.,3.,42.,4.,Zinc);
                Box(Edge-12.,Y+409.,97.,1.4,17.,5.,White);
            }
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
            if(!Pair) Tree(1276.,1165.,627.,false,716,0.,0.,3);
            Tree(-404.,Pair?2115.:1365.,543.,false,723);
            Tree(-2125.,-875.,633.,false,724,0.,0.,1);
            AvenueBed();
            Tree(-3201.,720.,748.,true,725);
            Tree(3649.+B.rearOffset(),-972.,900.,true,728);
            Tree(2848.+B.rearOffset(),887.,672.,false,729);
        }
        // A birch, a pine, a cherry and a Norway maple among the gardens further out.
        Tree(1247.,-2923.,801.,false,720,0.,0.,1);
        Tree(1344.,3547.,551.,true,721,0.,0.,1);
        Tree(-277.,-3086.,478.,false,722);
        Tree(-2335.,2481.,570.,false,726,0.,0.,3);
        Tree(-3351.,-2680.,811.,false,727,0.,0.,2);
        Tree(3536.+B.rearOffset(),2667.,821.,false,730);
        for(const double Y:LaneLightY) StreetLamp(Y);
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
        // Near lawn only: the sward is not one even carpet. Drier, paler
        // islands and lusher, darker ones lie over the mower passes, each
        // from two turned slabs so no patch reads as a rectangle, and a few
        // low clumps of clover blossom stand at the edges. Pale, broad and
        // close to the grass in tone: bright centimetre dots would only
        // shimmer from the yard camera. Its own stream leaves every other
        // placement where it was; all of it stays below z=0, clear of
        // feet, ballast and cables. The lawns of the other gardens and the
        // fields beyond keep their two tones.
        {
            FRandomStream Sward(7741);
            const bool Lane=!B.fence() && !B.balcony();
            const double FrontEnd=B.fence()?1040.:B.balcony()?430.:B.house().front-70.;
            auto Island=[&](double X,double Y,bool Dry)
            {
                const double Reach=Sward.FRandRange(34.f,78.f);
                const float Yaw=Sward.FRandRange(0.f,180.f);
                const double Top=(Dry?-.5:-.34)+Sward.FRandRange(0.f,.1f);
                for(int K=0;K<2;++K)
                {
                    const double Long=Reach*(K?.74:1.),Wide=Reach*(K?.62:.46),High=.52-.03*K;
                    Part(FVector(X+K*Reach*.17,Y-K*Reach*.12,Top-.035*K-High*.5),FVector(Long,Wide,High),
                         // Seen in the engine: the straw tone read as sheets of
                         // card on the lawn. Both tones now sit close to the turf.
                         Dry?0x727d47:0x788851,FRotator(0.,Yaw+K*57.,0.).Quaternion());
                }
            };
            auto Blossom=[&](double X,double Y)
            {
                for(int K=0;K<4;++K)
                {
                    const double A=K*1.9+X,D=K?Sward.FRandRange(7.f,19.f):0.;
                    const double Size=Sward.FRandRange(5.f,7.5f);
                    Part(FVector(X+D*std::cos(A),Y+D*std::sin(A),-.25-.02*K),FVector(Size,Size,.3),
                         K%2?0xd8d3b4:0xc9c89c,FQuat::Identity,1);
                }
            };
            if(!B.roof())
                for(int J=0;J<14;++J)
                {
                    const double X=Sward.FRandRange(-690.f,float(FrontEnd));
                    const double Y=Sward.FRandRange(-640.f,640.f);
                    if(Lane && X<-340. && X>-640.) continue;
                    Island(X,Y,J%3!=0);
                    if(J%4==1) Blossom(X+Sward.FRandRange(40.f,90.f),Y+(Y<0.?-1.:1.)*Sward.FRandRange(10.f,50.f));
                }
            for(double Side:{-1.,1.})
                for(int J=0;J<8;++J)
                {
                    const double X=Sward.FRandRange(-660.f,B.homeStyle==2 && Side>0.?-110.f:690.f);
                    const double Y=Side*Sward.FRandRange(860.f,1360.f);
                    Island(X,Y,J%3==0);
                    if(J%3==1) Blossom(X+Sward.FRandRange(-60.f,60.f),Y+Side*Sward.FRandRange(20.f,70.f));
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
    void PlantedVerges(const solar::Build& B,double Front,double Offset,double Span)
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
                if(X+70.>Front+Span) continue;
                const bool Flower=I!=(Side>0.?2:1);
                Plant(Flower?96:97,X,Side*(751.+Offset),1.36,D.FRandRange(.61f,.73f),D.FRandRange(.73f,1.08f));
                Plant(98,X+D.FRandRange(29.f,46.f),Side*(734.+Offset),1.36,D.FRandRange(.56f,.82f),D.FRandRange(.52f,.87f));
                if(Flower || I==1)
                    Plant(97,X-D.FRandRange(25.f,48.f),Side*(741.+Offset),1.36,.63,D.FRandRange(.45f,.79f));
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
        // Leave the opening around the tree's buttress roots. Moving the
        // editable tree away must not leave the old stone bed or its flowers.
        if(!B.customEnvironment) for(int I=0;I<5;++I)
        {
            const double X=-2235.+I*54.;
            const double Y=-875.+(I%2?1.:-1.)*D.FRandRange(51.f,68.f);
            Plant(I%2?98:97,X,Y,-.94,D.FRandRange(.74f,.99f),D.FRandRange(.53f,.95f));
            if(I<3) Thicket(D,FVector(-2302.,-927.+I*57.,-1.),D.FRandRange(59.f,112.f),122.,7);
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
                Plant(I%4?97:96,220.+I*118.+D.FRandRange(-21.f,21.f),D.FRandRange(853.f,891.f)+Offset,
                      -.92,D.FRandRange(.86f,1.03f),D.FRandRange(.73f,1.04f));
        }
    }

    // Multi-stem hazels between the last houses and the field margins.
    // A leaning fork carries several crowns, each with a lit leader and
    // shaded, hanging side shoots. Keep the land between groups visible.
    void Coppice(double X,double Y,double Height,int Seed)
    {
        using namespace solarpaint;
        if(!HasLeafCards) return;
        FRandomStream R(Seed);
        const auto Up=FVector::UpVector;
        const auto Base=FVector(X,Y,-1.);
        const double Phase=R.FRand()*2.*UE_PI;
        for(int I=0;I<3;++I)
        {
            const double A=Phase+I*2.39+R.FRandRange(-.4f,.4f);
            const FVector Out(std::cos(A),std::sin(A),0.),Side(-Out.Y,Out.X,0.);
            const double H=Height*(I?R.FRandRange(.59f,.88f):1.);
            const auto Fork=Base+(Out*.069+Up*.35)*H;
            const auto Tip=Fork+(Out*(I?.14:.024)+Up*.39)*H;
            Beam(Base+Out*H*.011,Fork,H*.036,Bark,true);
            Beam(Fork,Tip,H*.019,Bark);
            for(int J=0;J<4;++J)
            {
                const double Sign=J%2?1.:-1.;
                const auto P=FMath::Lerp(Fork,Tip,.31*J);
                const auto D=(Out*(J==3?-.32:1.)+Side*Sign*R.FRandRange(.4f,1.6f)).GetSafeNormal();
                const auto Q=P+(D*(.17-.029*J)+Up*(.079+.017*J))*H;
                Beam(P,Q,H*.013,Bark);
                for(int K=0;K<5;++K)
                {
                    const double S=K%2?1.:-1.;
                    const auto Stem=FMath::Lerp(P,Q,.2+.2*K);
                    const auto Axis=(D*.65+Side*S*.44+Up*R.FRandRange(-.32f,1.2f)).GetSafeNormal();
                    const auto Across=FVector::CrossProduct(Axis,Up)+Up*R.FRandRange(-.67f,.67f);
                    const double Reach=H*R.FRandRange(.16f,.24f);
                    Branch(Stem,Stem+Axis*Reach,Across,Reach*1.12,K<2?LeafB:LeafA);
                }
            }
        }
        Thicket(R,Base,Height*.29,Height*.47,7);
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
        Coppice(-1975.,2973.,452.,6184);
        Coppice(-1867.,-2928.,373.,6159);
        Coppice(1596.,3219.,509.,7131);
        Coppice(1437.,-4135.,391.,6289);
        Coppice(4208.,-1184.,596.,5238);
        Coppice(4112.,1383.,472.,6155);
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

    // The street lime (models 106 and 107) is authored for 13 to 17 m, with
    // finer shoots than the garden trees. Without the import the upright
    // garden maple stands in, so a partial build never shows a bare row.
    void Linde(double X,double Y,double Height,int Seed)
    {
        using namespace solarpaint;
        if(!HasLeafCards || !HasModel(106) || !HasModel(107))
        {
            Tree(X,Y,Height,false,Seed);
            return;
        }
        FRandomStream R(Seed);
        const FVector Root(X,Y,-1.);
        const double Phase=R.FRand()*6.283185;
        const auto Heading=FRotator(0.,Phase/solar::rad,0.).Quaternion();
        const FVector Scale=FVector(R.FRandRange(.94f,1.06f),R.FRandRange(.94f,1.06f),1.)*(Height/600.);
        // Beyond 30 m the same lime with every other limb (models 120 and
        // 121) is a third of the triangles.
        const int Lod=X*X+Y*Y>3000.*3000. && HasModel(120) && HasModel(121)?120:106;
        Model(Lod,Root,Heading,Scale,0xd9dfe1);
        Model(Lod+1,Root,Heading,Scale,Seed%3?0xe9f6dc:0xd8f2ff);
        TreeGround(R,Root,Height,Phase);
    }

    // The standard apple (models 108 and 109) for the orchard meadow: a
    // short stem under a low, wide crown. Falls back to the garden tree.
    void Apfel(double X,double Y,double Height,int Seed)
    {
        using namespace solarpaint;
        if(!HasLeafCards || !HasModel(108) || !HasModel(109))
        {
            Tree(X,Y,Height,false,Seed);
            return;
        }
        FRandomStream R(Seed);
        const FVector Root(X,Y,-1.);
        const double Phase=R.FRand()*6.283185;
        const auto Heading=FRotator(0.,Phase/solar::rad,0.).Quaternion();
        const FVector Scale=FVector(R.FRandRange(.92f,1.08f),R.FRandRange(.92f,1.08f),1.)*(Height/600.);
        // The rows behind the houses stand 35 m away and more. The garden
        // orchard tree has the same habit at two thirds of the triangles.
        const int Lod=X*X+Y*Y>3000.*3000. && HasModel(62) && HasModel(63)?62:108;
        Model(Lod,Root,Heading,Scale,0xf2e5d6);
        Model(Lod+1,Root,Heading,Scale,Seed%3?0xfff0ce:0xf1f6d2);
        TreeGround(R,Root,Height,Phase);
    }

    // Two selectable surroundings on top of the village (solarlook::Scene.
    // Surroundings). Scenery only: nothing here is a planner object or
    // enters the yield model, and all of it leaves with the neighbourhood.
    // Lindenallee: old limes in kerbed beds at both edges of the carriageway
    // and along the rear lane. Streuobstwiese: standard fruit trees in tall
    // grass beside the plot and on the open margins behind the houses.
    void LimeBed(double X,double Y,double Side)
    {
        using namespace solarpaint;
        // A 1.3 x 2.0 m bed built out from the kerb, as in a calmed street.
        Box(X,Y,1.3,130.,200.,5.,0x60432d);
        for(int I=0;I<7;++I)
            Box(X-Side*69.,Y-90.+I*30.,3.4,9.,29.4,9.,I%3?0x92979a:0xaba9a4);
        for(double End:{-1.,1.})
            for(int I=0;I<4;++I)
                Box(X-Side*48.+Side*I*32.,Y+End*104.,3.4,30.8,9.,9.,I%2?0x92979a:0xaba9a4);
    }
    void Surroundings(const solar::Build& B,bool Pair)
    {
        using namespace solarpaint;
        const int Kind=solarlook::Scene.Surroundings;
        if(!Kind) return;
        FRandomStream R(88417);
        if(Kind==1)
        {
            // Gullies, lamp columns and service covers along each kerb.
            const double FarTaken[]={-3496.,-2391.,-1286.,-181.,924.,2029.,3134.,-3640.,-1575.,820.,3100.,-1853.,1240.,3488.};
            const double NearTaken[]={-3134.,-2029.,-924.,181.,1286.,2391.,3496.};
            // Nearest place along the kerb that keeps 2.4 m to every gully,
            // lamp column and cover. A single pass used to push a bed off one
            // cover and onto the next gully. More than 3 m away the bed is
            // left out, so the row keeps its rhythm.
            constexpr double None=1.e9;
            auto Clear=[=](double Y,const double* Taken,int Count)
            {
                for(int Step=0;Step<=15;++Step)
                    for(double Sign:{1.,-1.})
                    {
                        const double Try=Y+Sign*20.*Step;
                        bool Free=true;
                        for(int I=0;I<Count;++I) Free&=std::abs(Try-Taken[I])>=240.;
                        if(Free) return Try;
                    }
                return None;
            };
            int Seed=8100;
            for(double At=-4275.;At<=4275.;At+=950.)
            {
                // Far kerb. Leave the camera arc opposite the worksite open,
                // and the whole length a delivery may use when it has to
                // stop left of the usual lane (alternate lanes end at 14.5 m).
                double Y=Clear(At+R.FRandRange(-45.f,45.f),FarTaken,14);
                if(Y<None && !(Y>-1950. && Y<1560.))
                {
                    const double Height=R.FRandRange(1380.f,1620.f);
                    const double X=-1490.+R.FRandRange(-8.f,8.f);
                    LimeBed(-1490.,Y,-1.);
                    Linde(X,Y,Height,Seed);
                }
                ++Seed;
                // Near kerb. Stop well short of the player's plot, the
                // delivery crossing and the lanes beside it, also where a
                // duplex widens the plot.
                Y=Clear(At+475.+R.FRandRange(-45.f,45.f),NearTaken,7);
                if(Y<None && (Y<-1600. || Y>(Pair?2700.:1600.)) && Y<4500.)
                {
                    const double Height=R.FRandRange(1340.f,1580.f);
                    const double X=-970.+R.FRandRange(-8.f,8.f);
                    LimeBed(-970.,Y,1.);
                    Linde(X,Y,Height,Seed);
                }
                ++Seed;
            }
            // A second row closes the view behind the gardens, 2.85 m inside
            // the lane so the root plates stay off its kerb. The two nearest
            // stand beside the player's house, never behind its roof, and are
            // kept lower.
            const double Lane=B.rearLane();
            for(double At=-4050.;At<=4050.;At+=900.)
            {
                const double Y=At+R.FRandRange(-40.f,40.f);
                ++Seed;
                if(std::abs(Y)<(Pair?2700.:1250.) || std::abs(Y-887.)<420.) continue;
                const double Height=std::abs(Y)<1700.?R.FRandRange(1120.f,1300.f):R.FRandRange(1250.f,1480.f);
                const double X=Lane-285.+R.FRandRange(-15.f,15.f);
                Linde(X,Y,Height,Seed);
            }
            return;
        }
        auto Grass=[&](double U,double Y,int Count,int Keep,double Near,double Far)
        {
            // Uncut grass under and between the crowns. Each tuft has close to
            // four thousand triangles, and at full count they cost as much as the trees.
            // Draw every tuft from the stream so the trees stay where they
            // are, but place only Keep of each Count, a little larger.
            if(!HasModel(97)) return;
            const float Grow=Keep<Count?1.2f:1.f;
            for(int K=0;K<Count;++K)
            {
                const double A=K*6.283185/Count+R.FRandRange(-.4f,.4f);
                const double D=R.FRandRange(float(Near),float(Far));
                const float Yaw=R.FRandRange(0.f,360.f);
                const float Wide=R.FRandRange(1.5f,2.1f),Deep=R.FRandRange(1.5f,2.1f),Tall=R.FRandRange(1.2f,1.7f);
                if(K*Keep%Count>=Keep) continue;
                Model(97,FVector(U+D*std::cos(A),Y+D*std::sin(A),-1.),FRotator(0.,Yaw,0.).Quaternion(),
                    FVector(Wide*Grow,Deep*Grow,Tall),K%3?0xf3dfac:0xe6f0c0);
            }
        };
        // Beside the plot, where the default cameras look across the lawn.
        // Clear of both neighbours, the fences and the existing garden trees.
        // A duplex keeps the open side only: its other half fills the right.
        int Seed=8300;
        const FVector2D Beside[]={{-360.,-1190.},{330.,-1240.},{1010.,-1180.},{210.,1210.},{760.,1290.},{-420.,1180.}};
        for(int I=0;I<(Pair?3:6);++I)
        {
            const double Height=R.FRandRange(440.f,520.f);
            Apfel(Beside[I].X,Beside[I].Y,Height,++Seed*3);
            Grass(Beside[I].X,Beside[I].Y,6,4,120.,300.);
        }
        // Rows on the level margins behind both rows of houses. Skip the
        // field shrubs at every 17.1 m and the tall trees already there.
        const FVector2D Taken[]={{-3201.,720.},{-3351.,-2680.},{3649.,-972.},{3536.,2667.},{4208.,-1184.},{4112.,1383.}};
        // The third row stands beyond the rear gardens and their hedges.
        for(const double X:{-3980.,-3560.,4380.})
            for(double At=-4180.;At<=4180.;At+=880.)
            {
                const double Y=At+(X==-3560.?440.:0.)+R.FRandRange(-60.f,60.f);
                const double U=X+R.FRandRange(-55.f,55.f);
                ++Seed;
                if(std::abs(Y)>4300.) continue;
                bool Free=true;
                for(const auto& T:Taken) Free&=FVector2D::Distance(T,FVector2D(U,Y))>560.;
                if(X==-3980. && std::abs(std::fmod(std::abs(Y)+855.,1710.)-855.)<330.) Free=false;
                // In a duplex the rear neighbours stand closer to this row.
                if(Pair && X>0. && std::abs(Y)>2600.) Free=false;
                if(!Free) continue;
                const double Height=R.FRandRange(450.f,560.f);
                Apfel(U,Y,Height,Seed*3);
                Grass(U,Y,5,2,150.,330.);
            }
    }

    void Landscape(const solar::Build& B)
    {
        using namespace solarpaint;
        const bool CountryRoad=Farmland(!B.emptyLot);
        Box(0.,0.,-13.,CountryRoad?9400.:110000.,CountryRoad?9600.:110000.,24.,0x6a854e);
        Street(CountryRoad,!B.emptyLot && !B.park());
        // Fill the narrow joint between the public walk and the paved
        // delivery apron at its surveyed height (CrossingHeight).
        if(B.roof())
            for(int J=0;J<36;++J)
                Box(-746.5,-638.75+J*36.5,-1.9,25.4,35.9,4.,J%4?0x8c9493:0x92979a);
        const bool Pair=B.homeStyle==2;
        const auto Facade=B.house();
        const double FenceX=B.fence()?345.:B.gardenEdge()+32.;
        const double Rear=B.fence()?Facade.back+38.:B.depthStep>0?FMath::Max(1521.,Facade.back+38.):1521.;
        const double GardenSide=B.fenceSide();
        const double SideOffset=GardenSide-789.;
        const double BorderRun=B.gardenCut()?FMath::Min(734.,Facade.front-FenceX-36.):734.;
        if(!B.emptyLot)
        {
            Neighbourhood(B,Pair);
            if(!B.park())
            {
                BorderPlants(FenceX,SideOffset,BorderRun);
                PlantedVerges(B,FenceX,SideOffset,BorderRun);
                Lawns(B);
                OrchardEnds();
                Surroundings(B,Pair);
            }
        }

        // The narrow privacy fences belong to the player's plot. In a duplex
        // stop the shared run before the second half's front wall.
        FRandomStream R(5021);
        for(double Side:{-1.,1.})
        {
            const double Y=GardenSide*Side;
            const double Stop=Side>0. && Pair?Facade.front-53.:Rear;
            // Low return kerbs identify the new property line while the
            // centre stays open for the door, delivery and installation.
            if(B.gardenCut())
            {
                constexpr double Gate=579.;
                const double Reach=GardenSide-Gate;
                Box(B.gardenEdge()-5.,Side*(Gate+Reach*.5),2.,9.,Reach,6.,0x8c9493);
                Box(B.gardenEdge()+12.,Y,2.,25.,9.,6.,0x8c9493);
            }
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
                const double Against=(R.FRandRange(724.f,765.f)+SideOffset)*Side;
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
