    // Included in FSolarPainter. Move the actual support mesh, including a
    // two-module rail, as one rigid part. Nothing is copied into the save.
    void LooseRack(const solar::Game& G)
    {
        using namespace solarpaint;
        using Kind=solar::Part;
        const bool Landing=G.placement>0. && G.rig.cursor>0;
        if(!G.rigging() || (!Landing && G.step!=solar::Step::Assembly)) return;
        const auto& Piece=Landing?G.rig.pieces[G.rig.cursor-1]:G.rig.active();
        if(Piece.type>Kind::Arm) return;
        const auto B=G.working(Piece.panel);
        if(Piece.type==Kind::RoofHook)
        {
            if(Landing)
                for(int K=std::max(0,G.rig.cursor-G.movingHooks);K<G.rig.cursor;++K)
                {
                    const auto& Hook=G.rig.pieces[K];
                    Mount(B,Hook.panel,true,nullptr,&Hook,true,FVector::ZeroVector,false,1.-G.placement);
                }
            return;
        }
        Mount(B,Piece.panel,true,nullptr,&Piece,true);
        if(Piece.partner>=0) Mount(B,Piece.partner,true,nullptr,&Piece,true);
        const auto Normal=B.tile()?P(B.normal(Piece.panel)):FVector::UpVector;
        const auto Across=P(B.sideAxis(Piece.panel));
        const bool Front=Piece.type==Kind::ShortRail || Piece.type==Kind::Arm;
        const double Height=Piece.type==Kind::Carrier || Piece.type==Kind::Rail?26.:17.;
        const double T=Landing?1.-G.placement:0.;
        const bool Rear=B.balcony() && (Piece.type==Kind::HandrailHook || Piece.type==Kind::Arm);
        const auto Travel=Rear?-P(B.normal(Piece.panel)):Front?-FVector::ForwardVector:Normal;
        const auto Shift=Travel*(Height*(1.-solarwork::Ramp(T,.24,.81)))+
            Across*((Piece.slot%2==0?-1.:1.)*7.5*(1.-solarwork::Ramp(T,.07,.45)));
        // This is the first draw in the moving hands batch, never the static
        // installation. Keep the two halves of a shared rail in the same pose.
        for(auto& Pair:Queue) for(auto& Instance:Pair.Value)
            Instance.AddToTranslation(Shift);
        if(T>.62) return;
        auto Guide=[&](FVector Seat)
        {
            const FVector Toe=Seat+Travel*1.1;
            const FVector End=Seat+Shift;
            for(int K=0;K<5;++K)
                Beam(FMath::Lerp(Toe,End,K*.2),FMath::Lerp(Toe,End,K*.2+.11),.49,Mint,true);
            for(double S:{-1.,1.}) Beam(Toe,Toe+Travel*3.3+Across*(S*2.35),.66,Mint,true);
        };
        if(Piece.type==Kind::Carrier)
        {
            // Centre of each rubber foot at deck height, including rack yaw.
            for(int Row:{-1,1})
                Guide(P(B.foot(Piece.panel,Row,Piece.slot?1:-1))-
                    P(B.run(Piece.panel))*(Row*10.)-FVector(0.,0.,1.19));
        }
        else if(Piece.type==Kind::Rail)
        {
            // One hook per module on a shared length. A single isolated
            // module instead has two hooks under each of its shorter rails.
            const double Row=(Piece.slot?1.:-1.)*.25*B.panelHeight(Piece.panel);
            for(int PanelIndex:{Piece.panel,Piece.partner})
            {
                if(PanelIndex<0) continue;
                for(int Side:{-1,1})
                {
                    if(Side>0 && B.sharedHooks(PanelIndex)) continue;
                    Guide(P(B.local(PanelIndex,Row,B.hookPosition(PanelIndex,Side),-5.64)));
                }
            }
        }
        else Guide(P(Piece.point(B)));
    }

    // The static installation keeps all finished parts. This batch draws only
    // the remaining hardware and disappears when the real step is committed.
    void TeamAssembly(const solar::Game& G)
    {
        using namespace solarpaint;
        using Kind=solar::Part;
        using solar::Step;
        const auto& B=G.cfg;
        auto Screw=[&](const solar::Build& Frame,int I,int J,Step Phase,double T)
        {
            solarwork::FStroke Stroke;
            Stroke.Head=(1.-T)*3.2;
            Stroke.Spin=540.*T;
            Fastener(Frame,I,J,Phase,T>=.98,FVector::ZeroVector,Stroke);
        };
        if(G.canFinishPanels())
        {
            for(int I=G.index;I<B.count;++I)
            {
                const double T=G.crewProgress(I-G.index,B.count-G.index);
                const auto Axis=P(B.normal(I));
                const bool Placed=I==G.index && G.seated() && !B.wall();
                if(B.wall() || B.balcony())
                    Mount(B,I,true,nullptr,nullptr,false,Axis*(12.*(1.-solarwork::Ramp(T,0.,.40))));
                if(!Placed)
                    Panel(B,P(B.center(I))+Axis*(29.*(1.-solarwork::Ramp(T,.025,.79))),PoseOf(B,I),I);
                if(T<.76)continue;
                for(int J=Placed?G.fastener:0;J<B.joints(I,Step::Clamp);++J)
                    Screw(B,I,J,Step::Clamp,solarwork::Ramp(T,.76,1.));
                if(B.wall())
                    for(auto Which:{Step::WallAnchor,Step::Brace})
                        for(int J=0;J<B.joints(I,Which);++J)
                            Screw(B,I,J,Which,solarwork::Ramp(T,.76,1.));
            }
            return;
        }
        if(!G.rigging())
        {
            const auto Frame=G.working(G.index);
            for(int J=G.fastener;J<G.jointCount();++J)
                Screw(Frame,G.index,J,G.step,G.crewProgress(J-G.fastener,G.jointCount()-G.fastener));
            return;
        }
        const auto& Rig=G.rig;
        const auto Type=Rig.active().type;
        int End=Rig.cursor;
        while(End<Rig.size && Rig.pieces[End].type==Type)++End;
        const auto Staged=G.working(G.index);
        for(int K=Rig.cursor;K<End;++K)
        {
            const auto& Piece=Rig.pieces[K];
            const int I=Piece.panel;
            const auto& Frame=I==G.index?Staged:B;
            const double T=G.crewProgress(K-Rig.cursor,End-Rig.cursor);
            if(Type==Kind::Bolt)
            {
                Screw(Frame,I,Piece.slot,Step::Bolts,T);
                continue;
            }
            if(Type==Kind::Stone)
            {
                Stone(P(B.ballastBlock(I,Piece.slot))+FVector::UpVector*(15.*(1.-T)),FRotator(0.,B.angle(I),0.).Quaternion());
                continue;
            }
            const auto Direction=Type==Kind::HandrailHook || Type==Kind::Arm?-P(Frame.normal(I)):
                Type==Kind::ShortRail?-FVector::ForwardVector:
                Frame.panelSite(I)==solar::Site::Tile?P(Frame.normal(I)):FVector::UpVector;
            const double Lift=Type==Kind::Rail || Type==Kind::Carrier?26.:
                Type==Kind::Clip?3.:Type==Kind::Join?6.:Type==Kind::Cable?9.:17.;
            const FVector Offset=Direction*(Lift*(1.-T));
            Mount(Frame,I,true,nullptr,&Piece,true,Offset);
            if(Piece.partner>=0)Mount(Frame,Piece.partner,true,nullptr,&Piece,true,Offset);
        }
    }

    // Compact cordless tool. All dimensions below are in the tool's local
    // frame. The first point on its axis is always the working end of the bit.
    inline static const FVector DriverCrown{-15.8,0.,-1.6};
    inline static const FVector DriverHeel{-17.14,0.,-13.36};
    void PowerTool(const FTransform& Pose,const solarwork::FStroke& Stroke)
    {
        using namespace solarpaint;
        const FVector Tip=Pose.GetLocation();
        const FVector Axis=-Pose.GetUnitAxis(EAxis::X);
        const FVector Right=Pose.GetUnitAxis(EAxis::Y);
        const FVector Up=Pose.GetUnitAxis(EAxis::Z);
        const FQuat Frame=Pose.GetRotation();
        const FQuat Spin(Axis,Stroke.Spin*solar::rad);
        auto At=[&](double X,double Y=0.,double Z=0.){return Tip+Axis*X+Right*Y+Up*Z;};
        auto Ring=[&](double A,double Z,double D,int Finish){Beam(At(A),At(Z),D,Finish,true);};
        if(Stroke.Drilling)
        {
            Ring(.11,7.86,.65,Iron);
            Part(At(.11),FVector(.22,.96,.29),Alloy,Spin*Frame);
            for(double Side:{-1.,1.})
            {
                auto Flute=[&](int K)
                {
                    const double Angle=K*.61;
                    return At(.20+K*.158)+Spin.RotateVector((Right*std::cos(Angle)+Up*std::sin(Angle))*(Side*.338));
                };
                for(int K=0;K<36;++K) Beam(Flute(K),Flute(K+1),.23,Alloy,true);
            }
        }
        else
        {
            for(int K=0;K<3;++K)
                Part(At(1.95),FVector(4.09,.67,.39),Iron,FQuat(Axis,(Stroke.Spin+60.*K)*solar::rad)*Frame);
            Ring(4.,7.86,1.14,Alloy);
            Ring(4.17,4.52,1.2,Gold);
        }
        Ring(7.7,8.,2.34,Alloy);
        Ring(8.,10.1,2.77,Rubber);
        for(int K=0;K<12;++K)
        {
            const FQuat Angle=FQuat(Axis,(Stroke.Spin+30.*K)*solar::rad);
            Part(At(9.02)+Angle.RotateVector(Up)*1.39,FVector(1.58,.22,.14),K==0?Gold:Iron,Angle*Frame);
        }
        Ring(10.,10.64,3.8,Iron);
        Ring(10.61,11.38,4.5,Dark);
        Ring(11.37,12.32,5.1,Iron);
        Ring(12.32,12.79,5.34,Gold);
        Ring(12.78,19.65,5.69,Blue);
        Ring(19.6,20.36,5.55,Dark);
        Ring(20.36,21.03,4.93,Rubber);
        Ring(21.03,21.2,3.9,Iron);
        for(double Side:{-1.,1.})
        {
            for(int K=0;K<5;++K)
                Part(At(16.85+.53*K,Side*2.82),FVector(.26,.17,1.39),Rubber,
                     FQuat(Right,-.25)*Frame);
            Part(At(14.55,Side*2.79),FVector(2.4,.15,1.14),Dark,Frame);
            Part(At(14.23,Side*2.89),FVector(1.39,.12,.19),Gold,Frame);
        }
        // The glove was moulded around a 27.8 mm grip. Its finger axis
        // follows this same segment, including at the base of the trigger.
        Beam(Pose.TransformPosition(DriverCrown),Pose.TransformPosition(DriverHeel),2.78,Rubber,true);
        Part(At(14.98+Stroke.Pressure*.17,0.,-4.18),FVector(1.,1.82,2.04),Gold,
             FQuat(Right,.30-.08*Stroke.Pressure)*Frame);
        Part(At(13.15,0.,-2.74),FVector(1.84,2.18,.74),Dark,Frame);
        Part(At(12.21,0.,-2.71),FVector(.11,1.36,.44),Stroke.Pressure>.06?White:Iron,Frame);
        Part(At(17.24,0.,-13.63),FVector(7.29,5.32,.71),Blue,Frame);
        Part(At(17.24,0.,-15.20),FVector(8.35,5.54,2.65),Dark,Frame);
        Part(At(17.24,0.,-16.33),FVector(8.53,5.65,.53),Rubber,Frame);
        Part(At(13.09,0.,-14.69),FVector(.28,3.35,.86),Gold,Frame);
    }

    void AnchorBore(FVector Target,FVector Axis,const solarwork::FStroke& Stroke,double T)
    {
        using namespace solarpaint;
        const FVector Entry=Target-Axis*1.2;
        if(Stroke.Bore>0.)
            Beam(Entry,Entry+Axis*.04,.35+.72*solarwork::Ramp(Stroke.Bore,0.,.075),Shadow,true);
        else
        {
            for(auto D:{FVector::RightVector,FVector::UpVector})
                Beam(Entry+Axis*.04-D*.51,Entry+Axis*.04+D*.51,.094,Gold,true);
        }
        if(Stroke.Cut<=0.) return;
        for(int I=0;I<12;++I)
        {
            // Eject at the lip of the bore. Stagger ballistic paths, fading
            // each chip at both ends so the reset is hidden between passes.
            const double Life=std::fmod(T*14.+I*.618,1.);
            const FVector Shift=Axis*(.28+Life*(1.6+I*.21))+FVector::RightVector*(std::sin(4.3*I)*Life*4.)+
                FVector::UpVector*(1.7*Life*std::cos(I*.84)-9.8*Life*Life);
            const double Fade=solarwork::Ramp(Life,0.,.09)*(1.-solarwork::Ramp(Life,.73,1.));
            Ellipsoid(Entry+Shift,FVector((.12+.043*(I%3))*Stroke.Cut*Fade),I%2?Timber:0xe9ded2);
        }
    }
