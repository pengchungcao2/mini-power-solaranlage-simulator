    #include "SolarTools.inl"
    // Included inside FSolarPainter. All contacts and limb lengths are in cm.
    void WorkHands(const solar::Game& G,FVector Eye,FRotator Look,double Phase,
                   FTransform PanelPose,FTransform ToolPose)
    {
        using solar::Step;
        if(G.stage!=solar::Stage::Work || G.editing || G.phone) return;
        const auto& B=G.cfg;
        if(G.crewLeft>0. && !G.linkView())
        {
            TeamAssembly(G);
            return;
        }
        if(!G.detail && G.rigging() && !G.holdingStone)
        {
            LooseRack(G);
            return;
        }
        if(B.balcony() && (G.step==Step::Receive || G.step==Step::Carry || G.step==Step::Align))
        {
            // Keep the carry handles on the panel. The player moves it
            // from the deck. Delivery personnel have already left.
            namespace crew=solar::balconycrew;
            const int I=G.index;
            const auto Axis=PanelPose.GetUnitAxis(EAxis::Y);
            const auto Along=PanelPose.GetUnitAxis(EAxis::X),Rear=-PanelPose.GetUnitAxis(EAxis::Z);
            const auto Delta=PanelPose.GetRotation()*PoseOf(B,I).Inverse();
            const auto Up=FVector::UpVector;
            for(int S:{-1,1}){
                const auto Crown=PanelPose.GetLocation()+Delta.RotateVector(solarpaint::P(B.handrailHook(I,S)-B.center(I)));
                const double Reach=Crown.Z-B.platform()-crew::handle(Crown.Z-B.platform());
                const auto Fix=Crown-Delta.RotateVector(Up)*Reach;
                const auto Grip=Fix+FVector::ForwardVector*3.1;
                // The stem leaves the rear channel where the handle is level
                // with it, otherwise it stands on the hook.
                const auto Channel=PanelPose.GetLocation()+Axis*(S*B.hookV(I))+Rear*((B.flex()?.46:1.75)+.9);
                const double Level=Along.Z>.3?(Fix.Z-Channel.Z)/Along.Z:1.e9;
                if(std::abs(Level)<=B.holeU()+1.5)Beam(Channel+Along*Level,Grip,2.66,solarpaint::Iron,true);
                else{
                    Beam(Crown,Fix,2.2,solarpaint::Iron,true);
                    Beam(Fix-FVector::ForwardVector*1.2,Grip,2.66,solarpaint::Iron,true);
                }
                Beam(Grip-Axis*18.,Grip+Axis*18.,2.8,solarpaint::Gold,true);
                for(double D:{-1.,1.})Beam(Grip+Axis*(D*9.),Grip+Axis*(D*18.),3.14,solarpaint::Rubber,true);
            }
            return;
        }
        const auto Stroke=G.detail?solarwork::Ratchet(G.torque,G.poweredBit(),
            G.step==Step::WallAnchor,G.currentJoint().edge()):solarwork::FStroke{};
        const bool Climbing=G.step==Step::Climb;
        const FVector Ahead=Climbing?FVector::ForwardVector:Look.Vector();
        const FVector Right=Climbing?FVector::RightVector:Look.RotateVector(FVector::RightVector);
        const FVector Up=Climbing?FVector::UpVector:Look.RotateVector(FVector::UpVector);
        constexpr int Shell=0x253945, Binding=0x172327, Knit=0x697276,
                      Grip=0x282e31, Welt=0x444e53, Trim=0xda7228;
        auto Ease=[](double T)
        {
            T=std::clamp(T,0.,1.);
            return T*T*(3.-2.*T);
        };
        auto Oval=[&](FVector A,FVector Z,double W,double H,FVector Across,int Tone,double Overlap)
        {
            Part((A+Z)*.5,FVector((Z-A).Size()+Overlap,W,H),Tone,
                 FRotationMatrix::MakeFromXY(Z-A,Across).ToQuat(),2);
        };
        // The tailored sleeve, rib knit and glove have different axes. Let
        // the cuff follow the forearm, while the glove stays on its contact.
        const bool Sewn=HasModel(24) && HasModel(25) && HasModel(26);
        const double Hoist=G.holdingStone?solarmotion::lift((Phase-.10)/.39):
            G.step==Step::Carry?solarmotion::lift((Phase-.34)/.38):0.;
        auto Arm=[&](FVector Wrist,double Side,FVector Fingers,FVector Dorsal,FVector ElbowBias)
        {
            // Choose the lower, outboard elbow solution. Contact stays locked
            // while head bob and the rise of each step flex the sleeve.
            // Protract the shoulder under load before straightening the elbow.
            // Tuck the elbows and bring the shoulders up as the weight comes
            // off the support. Use the same lift curve as the rigid load.
            FVector Shoulder=Eye-Ahead*(5.+Hoist*1.35)+Right*(Side*19.)-Up*(22.-Hoist*1.77);
            // Framing all four sockets moves the lens behind the installer.
            // Keep the shoulder within reach without stretching the sleeve.
            if(G.linkView() && solar::routing::solix(B))
                Shoulder+=Ahead*std::clamp(FVector::DotProduct(Wrist-Shoulder,Ahead)-51.,0.,31.);
            const FVector Aim=Wrist-Shoulder;
            const double Extend=Aim.Size()-56.;
            const double Glide=.5*(Extend+std::sqrt(Extend*Extend+16.));
            Shoulder+=Aim.GetSafeNormal()*(Climbing?std::min(11.25,Glide):
                9.5*Ease((Aim.Size()-52.)/17.));
            const FVector Reach=Wrist-Shoulder;
            const double L=std::max(Reach.Size(),.01);
            const FVector Line=Reach/L;
            const FVector Pole=Right*(Side*(.93-.29*Hoist))-Up-Ahead*(.21+.18*Hoist)+ElbowBias;
            const FVector Bend=(Pole-Line*FVector::DotProduct(Line,Pole)).GetSafeNormal();
            const double Span=std::clamp(L,15.,60.5);
            const double Along=(Span*Span+33.*33.-28.*28.)/(2.*Span);
            const FVector Elbow=Shoulder+Line*(Along*L/Span)+Bend*std::sqrt(33.*33.-Along*Along);
            const FVector Back=(Elbow-Wrist).GetSafeNormal();
            if(Sewn)
            {
                // Transport the palm frame into the sleeve. Projecting the
                // dorsal onto the arm would flip it at a bent wrist. Split a
                // little of the flex into the ribbing over the glove heel.
                const FQuat PalmBack=FRotationMatrix::MakeFromXZ(-Fingers,Dorsal).ToQuat();
                const FQuat Fore=FQuat::FindBetweenNormals(-Fingers,Back)*PalmBack;
                const FQuat Cuff=FQuat::Slerp(PalmBack,Fore,.83);
                const FQuat Upper=FRotationMatrix::MakeFromXY(Shoulder-Elbow,Right*Side).ToQuat();
                Model(24,Wrist+Fingers*.25,Cuff,FVector(1.05,1.035,1.044));
                Model(25,Wrist,Fore,FVector((Elbow-Wrist).Size()/28.,1.,1.));
                Model(26,Elbow,Upper,FVector((Elbow-Shoulder).Size()/33.,1.,1.));
                return;
            }
            // Asset-free fallback for an uncooked development project.
            auto Band=[&](double A,double Z,double D,int Tone)
            {
                Beam(Wrist+Back*A,Wrist+Back*Z,D,Tone,true);
            };
            Beam(Shoulder,Elbow,11.7,Shell,true);
            Ellipsoid(Elbow,FVector(11.9),Shell);
            Beam(Wrist+Back*4.,Elbow,8.8,Shell,true);
            Oval(Wrist+Back*6.,Elbow,11.1,10.8,Right,Shell,8.);
            // Bound jacket hem over the knitted glove cuff.
            Band(-1.3,4.7,7.3,Grip);
            Band(.8,1.3,7.55,Welt);
            Band(2.6,3.3,7.65,Trim);
            Band(4.,6.,9.1,Binding);
            Band(5.8,7.7,9.55,Shell);
            Band(7.5,7.86,9.65,Welt);
            Band(8.7,9.1,9.6,Knit);
        };

        // D runs from the wrist toward the knuckles. N points out of the
        // back of the glove. Thumb and finger lengths mirror across the grip.
        enum class Hold { Rung, Edge, Bar, Tie };
        auto Hand=[&](FVector C,FVector D,FVector N,double Side,Hold Kind,
                      double Depth,double Rise,double Open,FVector ElbowBias=FVector::ZeroVector)
        {
            const FVector Across=FVector::CrossProduct(N,D).GetSafeNormal();
            N=FVector::CrossProduct(D,Across).GetSafeNormal();
            auto At=[&](double X,double Y,double Z)
            {
                return C+D*X+Across*(Side*Y)+N*Z;
            };
            const bool Flat=Kind==Hold::Edge;
            const bool Round=Kind==Hold::Bar;
            const bool Tie=Kind==Hold::Tie;
            const double Tread=Climbing?Ease((Depth-3.18)/1.32):0.;
            const double Root=Tie?-5.78:Depth-(Flat?2.68:2.67)+.44*Tread;
            const double Top=Rise+(Flat?2.03:2.10);
            // Wrist flexion takes up the return stroke. Keep the finger pads
            // in the tool's local frame instead of sliding along the handle.
            const double Load=G.detail && Round?Stroke.Pressure:0.;
            const double Outboard=Climbing?1.52:Flat?1.18:.38;
            // The close-ups have continuous skin from the wrist to all five
            // fingertips. Their cylindrical and pinch grips have different
            // thumb saddles. Do not mix individual pieces of a missing pair.
            const int Palm=G.detail?(Tie?12:10):(Side>0.?14:16);
            const bool Tailored=HasModel(Palm) && HasModel(Palm+1) &&
                (G.detail || (HasModel(18) && HasModel(19) && HasModel(20) &&
                               HasModel(21) && HasModel(22) && HasModel(23)));
            const double Rollback=Tread*.29*(1.-Open);
            const FVector Wrist=Tailored?At(Root-8.67-Rollback,.69+.08*Load,Top-1.09+.11*Load):
                At(Root-8.6,Outboard+.51*Load,Top-1.42+.67*Load);
            Arm(Wrist,Side,D,N,ElbowBias);
            if(Tailored)
            {
                const FQuat Pose=FRotationMatrix::MakeFromXY(D,Across).ToQuat();
                const FVector Origin=At(Root,0.,Top);
                Model(Palm,Origin,Pose);
                Model(Palm+1,Origin,Pose);
                if(G.detail) return;
            }
            const FVector Heel=At(Root-6.25,Outboard*.52+.24*Load,Top-.24+.26*Load);
            if(!Tailored)
            {
                const FVector Ridge=At(Root+.35,.05,Top+.08);
                Oval(Wrist,Heel,7.3,5.02,Across,Grip,4.65);
                Oval(Heel-D*1.12,Ridge,9.12,3.98,Across,Grip,3.28);
                Oval(Heel-D*1.65+N*.74,Ridge+N*.46,8.94,3.26,Across,Knit,2.4);
            }
            // Rotate fixed-length bones, so even halfway through releasing a
            // grip the fingertips cannot shrink back through the knuckles.
            for(int I=0;I<4;++I)
            {
                constexpr double Offset[]={-3.18,-1.06,1.06,3.18};
                constexpr double Length[]={.945,1.,.945,.81};
                constexpr double Width[]={2.12,2.17,2.04,1.85};
                const double Y=Offset[I],K=Length[I],W=Width[I];
                const bool Pinch=Tie && I==0;
                const double Spread=Ease((Open-.055*I)/.835);
                const double Bend=1.-Spread;
                const double Splay=Y*.037*Spread;
                const double First=Tie?10.:17.;
                const double Second=Pinch?12.:Tie?68.:Round?82.:81.;
                // A broad landing post permits much less distal flexion
                // than the 27 mm handle. Let the little finger trail.
                const double Wrap=Climbing?95.:(I==3?107.:114.);
                const double Third=Pinch?2.:Tie?122.:Round?Wrap:93.;
                auto Bone=[&](double Size,double Closed,double Rest)
                {
                    const double Pitch=solar::rad*(Rest+(Closed-Rest)*Bend);
                    const FVector Along=D*std::cos(Splay)+Across*(Side*std::sin(Splay));
                    return (Along*std::cos(Pitch)-N*std::sin(Pitch))*(K*Size);
                };
                const double X=Root+(Tie?0.:(1.-K)*3.1);
                const FVector Base=At(X,Y,Top-(1.-K)*1.44);
                const FVector Mid=Base+Bone(3.68,First,-3.);
                if(Tailored)
                {
                    // The distal mesh includes a curved pad and DIP fold.
                    // Split its angular error between both ends as it opens.
                    const FVector Size(K,W*.5,W*.5);
                    const FQuat FirstPose=FRotationMatrix::MakeFromXY(Mid-Base,Across).ToQuat();
                    const FVector Axis=Bone(1.,Second+.45*(Third-Second-11.6),
                                             4.+I*1.5+.45*(5.+I*.5-11.6));
                    const FQuat LastPose=FRotationMatrix::MakeFromXY(Axis,Across).ToQuat();
                    Model(18,Base,FirstPose,Size);
                    Model(19,Base,FirstPose,Size);
                    Model(20,Mid,LastPose,Size);
                    continue;
                }
                const FVector End=Mid+Bone(2.7,Second,4.+I*1.5);
                const FVector Tip=End+Bone(2.32,Third,9.+I*2.);
                Oval(At(Root-4.3,Y*.72,Top+.45),Base+N*.15,W*1.14,2.58,Across,Knit,1.87);
                Oval(Base,Mid,W,W*1.04,Across,Welt,1.86);
                Oval(Mid,End,W*.96,W,Across,Grip,1.83);
                Oval(End,Tip,W*.91,W*.95,Across,Grip,1.76);
                // The rubber coating continues around each bent joint.
                Ellipsoid(Mid,FVector(W*.94),Grip);
                Ellipsoid(End,FVector(W*.89),Grip);
                Oval(Base+N*.84,Mid-D*.66+N*.78,W*.79,.58,Across,Knit,.86);
            }
            // Oppose the index finger on thin straps. A full-size grip wraps
            // below the handle, while the panel thumb stays on the near lip.
            if(Tailored)
            {
                // Solve the thumb around its saddle. Interpolating two free
                // joints separately makes the phalanges collapse on release.
                const double Broad=Tread*(1.-Open);
                const double Paver=G.holdingStone?1.:0.;
                const FVector Pivot=At(Root-4.50-1.41*Broad-.87*Paver,-4.25,
                    Top-1.47+.96*Broad+.30*Paver);
                const double PadZ=G.holdingStone?-3.14:Flat?(B.flex()?-1.74:-3.86):Round?-1.98:-.84;
                const double Offset=G.holdingStone?1.10:Flat?(B.flex()?.946:1.07):Round?.65:1.19;
                const FVector Pad=At(-Depth-Offset,-4.08,PadZ)-Pivot;
                const FVector Out=-Across*Side;
                const FVector Rest=D*5.28+Out*2.98+N*.49;
                const double Arc=std::sin(Open*UE_PI);
                const FVector Aim=(FMath::Lerp(Pad.GetSafeNormal(),Rest.GetSafeNormal(),Open)
                    + (Out*.53-D*(Climbing?.49:.64)+N*.26)*Arc).GetSafeNormal();
                constexpr double Proximal=3.65,Distal=2.85;
                const double Length=std::clamp(FMath::Lerp(Pad.Size(),Rest.Size(),Open),3.7,6.45);
                const double Along=(Length*Length+Proximal*Proximal-Distal*Distal)/(2.*Length);
                const FVector Pole=Out*(Climbing?.61:1.)-D*(Climbing?1.35:.27)+N*.2;
                const FVector Bend=(Pole-Aim*FVector::DotProduct(Aim,Pole)).GetSafeNormal();
                const FVector First=Aim*Along+Bend*std::sqrt(Proximal*Proximal-Along*Along);
                const FVector Last=Aim*Length-First;
                const FQuat ThumbPose=FRotationMatrix::MakeFromXY(First,Across).ToQuat();
                const FVector ThumbScale(Proximal/3.54,1.33,1.28);
                Model(21,Pivot,ThumbPose,ThumbScale);
                Model(22,Pivot,ThumbPose,ThumbScale);
                Model(23,Pivot+First,FRotationMatrix::MakeFromXY(Last,Across).ToQuat(),
                      FVector(Distal/2.94,1.24,1.21));
                return;
            }
            const FVector ThumbBase=At(Root-(Tie?2.96:5.13),-2.83,Top-.86);
            const FVector ClosedJoint=Tie?At(-3.64,-3.85,-1.22):
                At(-Depth-1.79,-4.58,Flat?-1.35:Round?-.58:.06);
            const FVector ClosedTip=Tie?At(-.12,-3.1,-1.39):
                At(Round?-Depth+.16:-Depth-1.31,Round?-3.41:-3.93,Flat?-4.01:Round?-Rise-1.27:-2.34);
            // Withdraw over the near corner, never diagonally through it.
            const double Sweep=Ease((Open-.64)/.36);
            auto Release=[&](FVector Start,FVector Finish)
            {
                const FVector Forward=D*FVector::DotProduct(Finish-Start,D);
                return FMath::Lerp(Start,Finish-Forward,Open)+Forward*Sweep;
            };
            const FVector ThumbJoint=Release(ClosedJoint,At(Root-3.56,-5.43,Top-1.56));
            const FVector ThumbTip=Release(ClosedTip,At(Root-.61,-6.32,Top-1.1))
                - D*(Round?6.6*Open*(1.-Open):0.);
            Oval(Heel,ThumbBase,3.96,4.23,N,Knit,3.31);
            Oval(ThumbBase,ThumbJoint,3.06,3.17,Across,Welt,2.46);
            Oval(ThumbJoint,ThumbTip,2.54,2.66,Across,Grip,2.15);
        };

        if(G.linkView())
        {
            using namespace solarpaint;
            // The board-side plugs are animated by the harness. Only the
            // common output is seated by hand at the equipment.
            if(G.crewLeft>0.)
            {
                int N=0;
                for(int I=0;I<B.count;++I)
                {
                    if(G.linked(I)) continue;
                    const double T=G.crewProgress(N++,B.count-G.links);
                    const bool Split=B.branchCount(G.leadPort(I))>1;
                    if(!Split && I!=G.lead && T<=0.)continue;
                    Harness(B,I,T<.97,false,Split?solar::routing::BranchPair::travel*(1.-T):18.,
                            false,false,!G.branchView(),false,I==G.lead?G.branchPole:0);
                }
            }
            if(G.branchView())return;
            const int Selected=G.socketLead();
            if(Selected<0) return;
            const int Chosen=G.leadPort(Selected);
            const auto Axis=(P(G.socketAt(Selected,1.))-P(G.socketAt(Selected))).GetSafeNormal();
            const auto Sideways=FVector::RightVector;
            const auto Toward=FVector::CrossProduct(Sideways,Axis).GetSafeNormal();
            for(int I=0;I<B.count;++I)
            {
                const int Port=G.leadPort(I);
                if(!G.socketVisible(I)) continue;
                const bool SelectedPort=Port==Chosen;
                const double Seat=G.portSeated(Port)?1.:SelectedPort?G.plugTravel():0.;
                const int Band=Seat>=1.?Mint:SelectedPort?Gold:Iron;
                const FVector Socket=P(G.socketAt(I));
                if(solar::routing::solix(B)){
                    const auto Pair=solar::routing::solixPort(B,I);
                    const double Gap=solar::routing::SolixPort::travel*(1.-Seat);
                    SolixPlugs(B,Pair,Gap,Band);
                    if(SelectedPort && G.plugging()){
                        const double Open=1.-Ease(G.plugTime/.12)+Ease((G.plugTime-.66)/.25);
                        const auto Forward=(P(B.unitAt(1.,0.,0.))-P(B.unitAt(0.,0.,0.))).GetSafeNormal();
                        // Leave the polarity bands clear of the cuff.
                        const auto Normal=FVector::CrossProduct(Forward,Sideways);
                        const auto GripAxis=(-Forward+Sideways*(Pair.onRight()?-.55:.55)+Normal*.095).GetSafeNormal();
                        const auto Palm=FVector::CrossProduct(GripAxis,Axis);
                        const auto Center=Socket+Axis*(Gap+2.95)-GripAxis*(11.*Open+5.27);
                        Hand(Center,GripAxis,Palm,-1.,Hold::Bar,.98,.79,Open,-Right*.38);
                    }
                    continue;
                }
                if(B.microPV()){
                    const int Slot=B.lines[I].port;
                    const auto Jack=solar::routing::hmsTail(B,Slot);
                    const double Gap=3.7*(1.-Seat);
                    HMSLink(B,Slot,Gap,Band);
                    if(SelectedPort && G.plugging()){
                        const double Open=1.-Ease(G.plugTime/.12)+Ease((G.plugTime-.66)/.25);
                        const auto Forward=(P(B.unitAt(1.,0.,0.))-P(B.unitAt(0.,0.,0.))).GetSafeNormal();
                        const auto GripAxis=(Forward-Sideways*(Jack.sign()*.31)).GetSafeNormal();
                        const auto Palm=FVector::CrossProduct(Axis,GripAxis);
                        const auto Center=P(Jack.at(B,0,Gap+2.1))-GripAxis*(10.*Open+1.5);
                        Hand(Center,GripAxis,Palm,1.,Hold::Bar,1.6,1.6,Open,Right*.22);
                    }
                    continue;
                }
                if(B.branchCount(Port)>1){
                    YOutlet(Socket,Axis,Sideways,Seat,Band);
                    if(SelectedPort && G.plugging()){
                        const double Open=1.-Ease(G.plugTime/.12)+Ease((G.plugTime-.66)/.25);
                        const FVector GripAxis=(Toward-Sideways*.64).GetSafeNormal();
                        const auto Center=Socket+Axis*(8.4*(1.-Seat)+3.2+3.1*Open)-GripAxis*(10.*Open);
                        Hand(Center,GripAxis,FVector::CrossProduct(Axis,GripAxis),1.,Hold::Bar,1.6,1.6,Open,Right*.22);
                    }
                    continue;
                }
                const FVector End=Socket+Axis*(11.5*(1.-Seat));
                // The raised elbow stays in the building batch. The last
                // length of jacket follows the keyed barrel into its seat.
                Beam(Socket+Axis*23.,End+Axis*5.,1.26,Rubber,true);
                Beam(End-Axis*1.1,End+Axis*.13,1.81,Alloy,true);
                Beam(End,End+Axis*4.6,3.21,Graphite,true);
                for(int N=0;N<4;++N){
                    const auto Collar=End+Axis*(.82+N*.86);
                    Beam(Collar,Collar+Axis*.34,3.8,N==0?Band:Iron,true);
                }
                Beam(End+Axis*4.6,End+Axis*5.25,2.85,Rubber,true);
                Beam(Socket-Axis*.92,Socket-Axis*.45,3.7,Band,true);
                if(!SelectedPort || !G.plugging()) continue;
                const double Open=1.-Ease(G.plugTime/.12)+Ease((G.plugTime-.66)/.25);
                const FVector GripAxis=(Toward-Sideways*.64).GetSafeNormal();
                const FVector Palm=FVector::CrossProduct(Axis,GripAxis);
                const auto Center=End+Axis*(4.7+4.*Open)-GripAxis*(10.*Open);
                Hand(Center,GripAxis,Palm,1.,Hold::Bar,1.6,1.6,Open,Right*.22);
            }
            return;
        }
        if(G.detail)
        {
            if(!B.fence())
            {
                const auto Joint=G.currentJoint();
                const auto Axis=solarpaint::P(Joint.axis);
                const FVector Target=ToolPose.GetLocation()-Axis*Stroke.Tip;
                if(G.step==Step::WallAnchor) AnchorBore(Target,Axis,Stroke,G.torque);
                if(!Stroke.Drilling)
                    Fastener(G.working(G.index),G.index,G.fastener,G.step,true,
                             Target-solarpaint::P(Joint.pos),Stroke);
                if(!G.driver) return;
                if(Stroke.Drilling || G.poweredBit())
                {
                    PowerTool(ToolPose,Stroke);
                    // The hand follows the rake of the pistol grip. A small
                    // rotation around it brings the index onto the trigger.
                    const auto Heel=ToolPose.TransformPosition(DriverHeel);
                    const auto Crown=ToolPose.TransformPosition(DriverCrown);
                    const auto Handle=(Crown-Heel).GetSafeNormal();
                    const FQuat Squeeze(Handle,.063*(1.-Stroke.Pressure));
                    const auto Dorsal=Squeeze.RotateVector(ToolPose.GetUnitAxis(EAxis::Y));
                    Hand(FMath::Lerp(Heel,Crown,.375),FVector::CrossProduct(Dorsal,Handle),Dorsal,
                         1.,Hold::Bar,1.37,1.37,0.,Right*(.19-.24*Stroke.Pressure));
                    return;
                }
                // The socket, wrist and screw share the driven stroke. On the
                // return, only the handle and fingers move.
                const FVector C=ToolPose.TransformPosition(FVector(-3.11,13.43,0.));
                // Roll the grip back on the pawl reset, then let the elbow
                // drive the last few degrees. The bar still passes through
                // the same line in the moulded glove on every frame.
                const FQuat Flex(ToolPose.GetUnitAxis(EAxis::Y),.118*Stroke.Pressure-.062);
                Hand(C,Flex.RotateVector(ToolPose.GetUnitAxis(EAxis::Z)),
                     Flex.RotateVector(-ToolPose.GetUnitAxis(EAxis::X)),
                     1.,Hold::Bar,1.37,1.37,0.,Right*(.25-.36*Stroke.Pressure));
            }
            else if(B.fence() && G.torque>0.)
            {
                // Pull the free end through the stationary buckle on the mesh.
                const FVector Axis=solarpaint::P(G.currentJoint().axis);
                const FVector Start=ToolPose.GetLocation()+Axis*.46;
                const FVector Tangent=(Right-Axis*FVector::DotProduct(Right,Axis)).GetSafeNormal();
                const FVector Pull=(Tangent+Axis*.84).GetSafeNormal();
                const FVector D=FVector::CrossProduct(Tangent,Axis).GetSafeNormal();
                const double Draw=Ease((G.torque-.06)/.83);
                const FVector C=Start+Pull*(9.6+7.25*Draw);
                Strip(Start,C+Pull*6.4,D,.9,.16,Grip);
                Hand(C,D,FVector::CrossProduct(D,Pull),1.,Hold::Tie,.5,.18,0.);
            }
            return;
        }
        if(G.step==Step::Ladder && (G.holdingLadder || G.ladderSet))
        {
            AccessLadder(B,PanelPose.GetLocation(),PanelPose.GetRotation(),
                G.ladderSet?Ease((Phase-.52)/.74):0.);
            if(G.holdingLadder)
                for(double Side:{-1.,1.})
                {
                    const auto C=PanelPose.TransformPosition(FVector(-Side*23.,-30.,0.));
                    const double GripTime=Ease((Phase-.27)/.27);
                    const auto Ready=Eye+Ahead*29.+Right*(Side*24.)-Up*43.;
                    const auto Rail=PanelPose.GetUnitAxis(EAxis::Y);
                    const auto Top=PanelPose.GetUnitAxis(EAxis::Z);
                    const double Open=1.-Ease((GripTime-.58)/.42);
                    Hand(FMath::Lerp(Ready,C,GripTime)+Top*(Open*GripTime*5.2),
                         Rail,Top,Side,Hold::Bar,3.2,3.2,Open);
                }
            return;
        }
        if(Climbing)
        {
            const int Count=B.rungs();
            const double Height=B.platform();
            for(double Side:{-1.,1.})
            {
                // One hand holds throughout the other hand's complete travel.
                // Using rung distance makes stopping and descending reversible.
                const int Lead=Side>0.?1:0;
                const double Cycle=(G.rung-Lead)*.5;
                const double Whole=std::floor(Cycle);
                const double T=std::clamp(((Cycle-Whole)*2.-.045)/.91,0.,1.);
                // Last real post grip on each side. Release one hand a rung
                // later than the other instead of reaching above the rail.
                const int Final=Count+3+(Count+3+Lead)%2;
                const int I=std::min(Final,6+Lead+int(Whole)*2);
                const int Next=std::min(Final,I+2);
                auto Contact=[&](int J)
                {
                    // Same tread centreline, projecting stile and two landing
                    // posts as the rendered ladder. Never invent extra rungs.
                    const int Beyond=J-Count;
                    if(Beyond>=3) return FVector(4.,B.ladderSide()+(Side<0.?-58.:59.),
                        Height+61.+23.*(Beyond-3));
                    const double Z=Beyond>0?Height+22.*Beyond:Height*J/Count;
                    return FVector(-104.+108.*(Z-4.)/(Height+56.),
                         B.ladderSide()+Side*(Beyond>0?30.:15.6),Z);
                };
                // CMU 14_34. Map the two distinct wrist trajectories to this
                // ladder's spacing. Keep captured depth, splay and elbow bias
                // in the free reach. Both ends are exactly on their contacts.
                const auto Path=solarmotion::reach(Side>0.,(T-.098)/.764);
                const double Move=Path.Progress;
                const double Lift=Ease(T/.24)*(1.-Ease((T-.666)/.269));
                const double Open=I!=Next?Ease(T/.19)*(1.-Ease((T-.818)/.182)):0.;
                const double Turn=FMath::Lerp(I>Count?1.:0.,Next>Count?1.:0.,Move);
                const double Release=G.rung-Final+6.;
                const double Leave=Ease((Release-.10)/.60);
                FVector C=FMath::Lerp(Contact(I),Contact(Next),Move);
                const double Clear=Ease((T-.065)/.21)*(1.-Ease((T-.703)/.207));
                if(I!=Next)
                {
                    C+=(Up*(1.-Turn)+Right*(Side*Turn))*(Lift*5.7)-Ahead*(12.4*Clear+Path.Draw);
                    C+=Right*(Side*2.35*Clear+Path.Side);
                }
                // Approach the widely spaced round landing posts diagonally.
                // Rotate around the post's vertical axis, preserving the grip.
                const double Post=FMath::Lerp(I>=Count+3?1.:0.,Next>=Count+3?1.:0.,Move);
                const double Yaw=.55*Post;
                // Both the rectangular tread and the stile share the actual
                // incline of AccessLadder. Only the landing posts are plumb.
                const double Rake=108./(Height+56.)*(1.-Post);
                const FVector D=(Ahead*std::cos(Yaw)+Right*(Side*std::sin(Yaw))-Up*Rake).GetSafeNormal();
                const FVector Across=Right*(Side*std::cos(Yaw))-Ahead*std::sin(Yaw);
                const FVector N=((Up+Ahead*Rake)*(1.-Turn)+Across*Turn).GetSafeNormal();
                // Open first and clear the far side of the round post
                // before withdrawing towards the chest.
                const double Peel=Ease((Release+.04)/.18)*(1.-Ease((Release-.12)/.40));
                C=FMath::Lerp(C+N*(4.5*Peel),Eye+Ahead*21.+Right*(Side*36.)-Up*58.,Leave)
                    -Ahead*(31.*Leave*(1.-Leave));
                Hand(C,D,N,Side,Turn>.5?Hold::Bar:Hold::Rung,
                     4.5-1.32*Turn-.20*Post,2.82+.36*Turn-.20*Post,
                     std::max(Open,Ease((Release+.03)/.21)),
                     (Right*Path.ElbowOut-Up*Path.ElbowDown)*(1.-Leave));
            }
            return;
        }
        if(G.holdingStone)
        {
            // The paver is 27.5 x 23 cm with a 7.4 cm body and thin top lip.
            // Hook four fingertips below each long side and brace the thumbs
            // against the upper face. Anchor both grips to the lifted paver.
            const FVector U=PanelPose.GetUnitAxis(EAxis::X);
            const FVector V=PanelPose.GetUnitAxis(EAxis::Y);
            const FVector Z=PanelPose.GetUnitAxis(EAxis::Z);
            for(double Side:{-1.,1.})
            {
                const double Settle=1.-solarmotion::pickup(Side>0.,Phase/.18).Close;
                const FVector C=PanelPose.GetLocation()-U*(7.95+Side*.18)+V*(Side*(11.54+.16*Settle));
                Hand(C,(U*.19-Z).GetSafeNormal(),V*Side,Side,Hold::Edge,4.36,.04,Settle*.15,
                     V*(Side*(.74-.23*Hoist))+Z*(.42-.22*Hoist));
            }
            return;
        }
        if(G.step==Step::Carry || G.step==Step::Receive || G.step==Step::Align)
        {
            const FVector U=PanelPose.GetUnitAxis(EAxis::X);
            const FVector V=PanelPose.GetUnitAxis(EAxis::Y);
            const FVector Normal=PanelPose.GetUnitAxis(EAxis::Z);
            const FVector Center=PanelPose.GetLocation();
            const double Face=FVector::DotProduct(Eye-Center,Normal)<0.?-1.:1.;
            const double Span=std::min(.28*B.panelWidth(G.index),30.);
            const double Limit=B.panelWidth(G.index)*.5-Span-7.;
            const double Offset=G.step==Step::Receive?
                std::clamp(FVector::DotProduct(Eye-Center,V),-Limit,Limit):-5.;
            const bool Releasing=G.step==Step::Align;
            const auto Release=solarmotion::releasePanel(Phase);
            if(Releasing && Release.pull>=1.) return;
            const double Sign=FVector::DotProduct(V,Right)<0.?-1.:1.;
            for(double Side:{-1.,1.})
            {
                const FVector C=Center+U*(.5*B.panelHeight(G.index))+V*(Offset+Sign*Side*Span);
                if(Releasing)
                {
                    // Start with the loaded hand pose. Pull the palms towards
                    // the body and below the view without reaching for the far rim.
                    const FVector Rest=Eye+Ahead*25.+Right*(Side*35.)-Up*52.;
                    const FVector Palm=FMath::Lerp(C+U*(5.2*Release.clear),Rest,Release.pull);
                    Hand(Palm,-Normal*Face,U,Side,Hold::Edge,B.flex()?.125:1.5,0.,Release.open);
                    continue;
                }
                const double Distance=(C-Eye).Size();
                // The lift may still be metres away.
                // Reach out only when a real edge is within arm's length.
                if(G.step!=Step::Carry && (Distance>88. || FVector::DotProduct(C-Eye,Ahead)<12.)) continue;
                // Phase is time since pickup. Lead slightly with the left hand,
                // clear the rim, then close the fingertips behind the panel.
                const bool Pickup=G.step==Step::Carry;
                const double T=Pickup?Phase/.34:1.-(Distance-67.)/21.;
                const auto Grasp=solarmotion::pickup(Side>0.,T);
                const double Reach=Pickup?(1.-Grasp.Approach)*(1.-Ease((T-.48)/.34)):1.-Ease((T-.1)/.64);
                const double Open=Pickup?1.-Ease((Grasp.Close-.45)/.55):1.-Ease((T-.67)/.33);
                const double Lift=13.5*Ease(T/.39)*(1.-Ease((T-.64)/.36));
                const FVector Ready=Eye+Ahead*31.+Right*(Side*26.)-Up*34.;
                Hand(FMath::Lerp(C,Ready,Reach)+U*Lift,-Normal*Face,U,Side,
                     Hold::Edge,B.flex()?.125:1.5,0.,Open);
            }
        }
    }
