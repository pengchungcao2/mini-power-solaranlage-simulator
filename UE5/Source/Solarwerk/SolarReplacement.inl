// The courier stays on the ground. Removal uses the current installation,
// placement and reconnection use the quoted installation until the test.
static void ReplacementSiteView(solar::Build& View,const solar::Game& G)
{
    const auto Stage=G.upgrade.phase;
    if(Stage>=solar::UpgradePhase::Place && Stage<solar::UpgradePhase::Done)
        solar::retrofit::swapPreview(View,G.upgrade.offer);
}

void ClearServiceView(const solar::Build& B)
{
    const auto Foot=solarpaint::P(B.unitPos());
    for(auto& Batch:Queue){
        Batch.Value.RemoveAll([&](const FTransform& Pose){
            const auto Axis=Pose.GetRotation();
            const auto H=Pose.GetScale3D().GetAbs()*50.;
            const auto R=Axis.GetAxisX().GetAbs()*H.X+Axis.GetAxisY().GetAbs()*H.Y+Axis.GetAxisZ().GetAbs()*H.Z;
            const auto D=Pose.GetLocation()-Foot;
            return D.Z+R.Z>1. && D.Z-R.Z<240. && D.X+R.X>-214. && D.X-R.X<32. &&
                   std::abs(D.Y)<R.Y+98.;
        });
    }
}

static bool ReplacementCamera(const ASolarPawn& Pawn,FVector& Eye,FRotator& Look,FVector& Aim)
{
    using Stage=solar::UpgradePhase;
    using namespace solarpaint;
    const auto& G=Pawn.Session;
    const auto& U=G.upgrade;
    const auto& O=U.offer;
    const auto S=U.phase;
    if(!O.includesMeter() || S<Stage::Mail) return false;
    auto B=G.cfg;
    ReplacementSiteView(B,G);
    const auto Face=B.unitAnchor().face;
    const double T=Pawn.UpgradeT;
    const int Task=Pawn.UpgradeTask;
    const auto Pad=solartruck::UpgradeLanding(G.cfg,O);
    const auto Gate=UpgradeGround(G.cfg,Pad);
    auto At=[&](double X,double Y,double Z){return P(B.unitAt(X,Y,Z));};
    const auto Q=Tilt(B.inclination(Face));
    const auto Parcel=Gate+FVector(0.,0.,O.pallet()?12.:0.);
    const auto BoxCenter=Parcel+FVector(0.,0.,UpgradeBoxHeight(O)*.46);
    const double Height=UpgradeAddedHeight(O);
    const auto BoxEye=BoxCenter+FVector(-158.-Height*1.14,-39.,135.+Height*.22);
    const bool Walking=S==Stage::Isolate && !Task;
    if(S==Stage::Delivery){
        if(Pad.pickup) PickupArrival(Gate,T,Eye,Aim);
        else if(O.pallet()) UpgradeCamera(G,T,Eye,Look,Aim);
        else{
            const double Progress=std::min(1.,T/.81);
            const double Door=UpgradeEase(Progress,.15,.32);
            const double Turn=UpgradeEase(Progress,.42,.67);
            const double SetDown=UpgradeEase(Progress,.91,1.);
            const auto Cargo=UpgradeParcel(B,O,Progress,Pad);
            // Stay to the side of the open door and the courier. Approach
            // the label from the opposite side to the departing worker.
            Aim=FMath::Lerp(UpgradeVanOrigin(Progress,Pad)+FVector(0.,52.,111.),
                Cargo+FVector(0.,0.,33.+SetDown*20.),Door);
            Eye=Aim+FVector(649.-348.*Door-271.*Turn,-1090.+643.*Door+71.*Turn,
                343.-170.*Door+19.*Turn);
        }
        const double Cut=UpgradeEase(T,O.pallet()?.83:.885,1.);
        Eye=FMath::Lerp(Eye,BoxEye,Cut);
        Aim=FMath::Lerp(Aim,BoxCenter,Cut);
        if(Pad.pickup) PickupEye(Gate,Aim,Eye);
        else if(!O.pallet()) solartruck::DeliverySight(B,Aim,Eye);
        Look=(Aim-Eye).Rotation();
        return true;
    }
    if(S==Stage::Unpack){
        Eye=BoxEye;
        Aim=BoxCenter;
        if(Pad.pickup) PickupEye(Gate,Aim,Eye);
        Look=(Aim-Eye).Rotation();
        return true;
    }
    Aim=At(0.,0.,39.);
    Eye=At(-166.,-31.,127.);
    if(Face==solar::Face::Terrace || solar::Build::indoor(Face))
        Eye=At(-115.,-13.,181.);
    if(S==Stage::Place && !Task && Height>0.){
        Aim=At(0.,0.,39.+Height*.5);
        Eye=At(-166.-Height*1.16,-31.,127.+Height*.51);
    }
    if(Walking && Pad.pickup){
        // Cut directly back to the installed device. Keep the player at
        // the normal isolation step without flying through a blocked route.
        Eye+=FVector(-39.,-16.,28.)*(1.-UpgradeEase(T));
    }else if(Walking){
        const double D=UpgradeEase(T,0.,1.);
        const double Bob=std::sin(T*UE_PI)*std::sin(16.*UE_PI*T)*2.1;
        if(solar::Build::indoor(Face)){
            // Change storeys at the entrance. Never fly through a wall
            // or show the ceiling between the two floor cutaways.
            if(T<.63){
                const double Walk=UpgradeEase(T,0.,.63);
                const auto Door=FVector(B.house().front,0.,136.);
                Eye=FMath::Lerp(BoxEye,Door-FVector(73.,0.,-13.),Walk);
                Aim=FMath::Lerp(BoxCenter,Door,UpgradeEase(T,0.,.32));
            }else{
                const double Left=1.-UpgradeEase(T,.63,1.);
                Eye+=FVector(-55.,-47.,50.)*Left;
            }
        }else{
            const double High=Face==solar::Face::Terrace?B.platform()+198.:
                B.house().roofZ(B.house().ridge())+148.;
            const bool Raised=Face==solar::Face::Roof || Face==solar::Face::Rear || Face==solar::Face::Terrace;
            const auto Arrival=Eye;
            Eye=FMath::Lerp(BoxEye,Arrival,D);
            if(Raised){
                const double Rise=UpgradeEase(T,0.,.52)*(1.-UpgradeEase(T,.55,1.));
                Eye.Z=FMath::Lerp(Eye.Z,std::max(High,Arrival.Z),Rise);
            }
            Aim=FMath::Lerp(BoxCenter,Aim,UpgradeEase(T,0.,.54));
        }
        Eye.Z+=Bob;
    }else if(S==Stage::Remove && O.replacesStorage() && Task>=1 && Task<=O.panels){
        if(solar::routing::solix(B)){
            const auto Shot=solar::routing::solixView(B,Task-1,false,false,UpgradeStack(B,0));
            Aim=P(Shot.aim);
            Eye=P(Shot.eye);
        }else{
            Aim=P(B.wireFinish(Task-1))+FVector::UpVector*UpgradeStack(B,0);
            Eye=Aim+Q.RotateVector({-68.,-11.,39.});
        }
    }else if(S==Stage::Remove && Task>=1 && Task<=O.panels){
        const auto Jack=solar::routing::hmsTail(B,B.lines[Task-1].port);
        Aim=P(Jack.at(B,0,4.));
        Eye=Aim+Q.RotateVector({-57.,Jack.sign()*8.,15.});
    }else if((S==Stage::Remove || S==Stage::Test) && !Task){
        Aim=At(7.,20.,7.);
        Eye=At(-56.,89.,42.);
    }else if(S==Stage::Reconnect && U.links<O.panels){
        if(solar::routing::solix(B)){
            const auto Shot=solar::routing::solixView(B,U.links,false,false,UpgradeStack(B,0));
            Aim=P(Shot.aim);
            Eye=P(Shot.eye);
        }else{
            Aim=At(-3.,solar::routing::socketY(B,B.lines[U.links].port),72.+UpgradeStack(B,0));
            Eye=Aim+Q.RotateVector({-68.,-11.,39.});
        }
    }else if(S==Stage::Place && Task==1 && (B.solixMeter() || B.dtsuMeter())){
        const double Slide=1.-UpgradeEase(T,.15,.82);
        Aim=At(-3.-26.*Slide,-36.,54.+9.*Slide);
        Eye=Aim+Q.RotateVector({-46.,6.,14.});
    }else if(S==Stage::Isolate || (S==Stage::Place && Task==1) || S==Stage::Test){
        Aim=At(-4.,-36.,46.);
        Eye=Aim+Q.RotateVector({-84.,-17.,45.});
    }
    Look=(Aim-Eye).Rotation();
    return true;
}

// Only the player's sleeves and gloves enter this first-person shot.
void ReplacementGlove(FVector Contact,FVector Forward,FVector Up,int Hand,FVector UpperArm=FVector::ZeroVector,double ElbowDrop=12.)
{
    using namespace solarpaint;
    const auto Frame=FRotationMatrix::MakeFromXZ(Forward,Up);
    const auto Side=Frame.GetUnitAxis(EAxis::Y);
    const auto Wrist=Contact-Forward*8.6+Up*1.2;
    const auto Elbow=Wrist-Forward*23.+Side*(Hand*10.)-Up*ElbowDrop;
    // The cabinet and AC close-ups see past the elbow. Carry the sleeve
    // out through the bottom of the view instead of ending at mid-screen.
    if(!UpperArm.IsNearlyZero() &&
       !Model(78,Elbow,FRotationMatrix::MakeFromZX(UpperArm,Side).ToQuat(),{1.,1.,UpperArm.Size()/31.8}))
        Beam(Elbow,Elbow+UpperArm,10.5,Graphite,true);
    if(Model(79,Wrist,FRotationMatrix::MakeFromZX(Elbow-Wrist,Side).ToQuat(),{1.,1.,(Elbow-Wrist).Size()/27.7})){
        Model(80,Wrist,FRotationMatrix::MakeFromXZ(Elbow-Wrist,Up).ToQuat());
        Model(Hand<0?81:83,Contact,Frame.ToQuat());
        Model(Hand<0?82:84,Contact,Frame.ToQuat());
    }else{
        Beam(Elbow,Wrist,8.2,Graphite,true);
        Part(Contact,{13.,8.4,7.1},Rubber,Frame.ToQuat(),2);
    }
}

bool Replacement(const ASolarPawn& Pawn)
{
    using namespace solarpaint;
    using Stage=solar::UpgradePhase;
    const auto& G=Pawn.Session;
    const auto& U=G.upgrade;
    const auto& O=U.offer;
    const auto S=U.phase;
    if(!O.includesMeter() || S<Stage::Mail) return false;
    if(S==Stage::Mail) return true;
    auto View=G.cfg;
    ReplacementSiteView(View,G);
    const auto& B=View;
    const double T=Pawn.UpgradeT;
    const int Task=Pawn.UpgradeTask;
    if(S==Stage::Delivery){
        if(O.pallet()) Freight(B,G.receipt,T,0.,&O);
        else UpgradeVan(G,std::min(1.,T/.81),UpgradeEase(T,.81,1.));
        return true;
    }
    const auto Q=Tilt(B.inclination(B.unitAnchor().face));
    const auto Up=Q.RotateVector(FVector::UpVector),F=Q.RotateVector(FVector::ForwardVector);
    const auto Side=FVector::RightVector;
    auto At=[&](double X,double Y,double Z){return P(B.unitAt(X,Y,Z));};
    const double Move=UpgradeEase(T,.15,.82);
    const double Reach=(S==Stage::Place && !Task?1.:UpgradeEase(T,.01,.17))*(1.-UpgradeEase(T,.8,1.));
    auto Grip=[&](FVector Contact,int Hand){
        if(Reach<=.001) return;
        const auto Slide=(F*30.+Up*27.-Side*(Hand*14.))*(1.-Reach);
        ReplacementGlove(Contact-Slide,F,Up,Hand);
    };
    auto Parcel=[&](double Opening){
        const auto Pad=solartruck::UpgradeLanding(G.cfg,O);
        const auto Ground=UpgradeGround(G.cfg,Pad);
        PickupBay(Pad,Ground);
        const auto Box=Ground+FVector(0.,0.,O.pallet()?12.:0.);
        if(O.pallet())UpgradeSkid(Ground,FQuat(FVector::UpVector,.5*UE_PI));
        UpgradeCarton(Box,FQuat::Identity,O,Opening);
        const auto Bottom=Box+FVector(0.,0.,2.6);
        UpgradeIncoming(O,Bottom,false);
        const FUpgradeSample Piece{O.unit,Bottom+FVector(0.,0.,UpgradeAddedHeight(O)),FQuat::Identity,false,-1,true};
        DeviceBody(B,nullptr,true,&Piece);
        return Box;
    };
    if(S==Stage::Unpack){
        const auto Box=Parcel(T);
        if(Reach>.001)for(int Hand:{-1,1}){
            const double H=UpgradeBoxHeight(O,T),Fold=UpgradeEase(T,.48,.96)*UE_PI*.5;
            const auto Touch=Box+FVector(-19.-(H-1.)*std::sin(Fold),Hand*18.,(H-1.)*std::cos(Fold)+6.);
            ReplacementGlove(Touch+FVector(-23.,0.,21.)*(1.-Reach),FVector::ForwardVector,FVector::UpVector,Hand);
        }
        return true;
    }
    const bool Walking=S==Stage::Isolate && !Task;
    const bool Old=S==Stage::Isolate || S==Stage::Remove;
    const bool Detach=S==Stage::Remove && Task>O.panels;
    const bool Mount=S==Stage::Place && !Task;
    if(S!=Stage::Done){
        // Move the entire rigid assembly, including its bracket. No second
        // machine is left behind in the permanent installation actor.
        const double Travel=Detach?Move:Mount?1.-Move:0.;
        const auto Delta=-F*(Travel*33.)+Side*(Travel*(B.unitAnchor().v>0.?-56.:56.))+
            Up*(21.*std::sin(Travel*UE_PI)+12.*Travel);
        if(Travel<.999 || Mount){
            DeviceBody(View,&G,true,nullptr);
            if(Travel>0.) for(auto& Batch:Queue)for(auto& Pose:Batch.Value) Pose.AddToTranslation(Delta);
        }
        if(Detach || Mount) for(int Hand:{-1,1})
            Grip(At(-8.,Hand*(Old?12.:UpgradeHalfWidth(O.unit)+2.5),Old?44.:31.+UpgradeStack(B,0)*.33)+Delta,Hand);
    }
    if(Old){
        for(int I=0;I<B.count;++I){
            const int Slot=B.lines[I].port;
            const bool Active=S==Stage::Remove && Task==I+1;
            if(S==Stage::Remove && Task>I+1)continue;
            Harness(B,I,Active,false,Active?Move*10.:0.);
            if(Active && O.replacesStorage()){
                Grip(solar::routing::solix(B)?P(solar::routing::solixPort(B,I).seat(B,0,Move*10.+3.1,UpgradeStack(B,0))):
                    P(B.wireFinish(I))+Up*(Move*10.+2.+UpgradeStack(B,0)),1);
            }else if(Active){
                const auto Jack=solar::routing::hmsTail(B,Slot);
                Grip(P(Jack.at(B,0,Move*10.+2.5)),Jack.sign()>0.?1:-1);
            }
        }
    }else if(S==Stage::Reconnect || S==Stage::Test || (S==Stage::Place && Task==2)){
        const bool Solix=solar::routing::solix(View);
        const double Travel=Solix?solar::routing::SolixPort::travel:11.;
        for(int I=0;I<B.count;++I){
            if(S==Stage::Place && Move*B.count<=I)continue;
            const bool Active=S==Stage::Reconnect && I==U.links;
            const double Gap=I<U.links?0.:Active?Travel*(1.-Move):Travel;
            Harness(View,I,Active,false,Gap);
            if(Active) Grip(Solix?P(solar::routing::solixPort(View,I).seat(View,0,Gap+3.1,UpgradeStack(View,0))):
                P(View.wireFinish(I))+Up*(Gap+2.+UpgradeStack(View,0)),1);
        }
        if(S==Stage::Place) Grip(Solix?At(0.,-37.,39.-14.*Move+UpgradeStack(View,0)):At(-3.,-17.+34.*Move,79.+UpgradeStack(View,0)),1);
    }
    if(Walking){
        // The player walks to the old unit. Keep the unpacked replacement
        // in the actual courtyard rather than parenting a box to the camera.
        if(!solartruck::UpgradeLanding(G.cfg,O).pickup &&
           (!solar::Build::indoor(B.unitAnchor().face) || T<.63)) Parcel(1.);
        return true;
    }
    // Local isolation switch and meter on a separate service post.
    const bool Live=S==Stage::Isolate?Move<.5:S==Stage::Done || (S==Stage::Test && Task && Move>.5);
    const auto Post=At(4.,-36.,1.);
    Part(Post,{18.,15.,2.},Iron,Q);
    Part(At(7.,-36.,25.),{3.,4.,49.},Zinc,Q);
    Part(At(0.,-36.,41.),{11.,13.,14.},0xe3e6e9,Q);
    Part(At(-5.65,-36.,41.),{1.,7.,10.},Graphite,Q);
    const double Toggle=S==Stage::Isolate?1.-Move:S==Stage::Done?1.:S==Stage::Test && Task?Move:0.;
    const auto Lever=At(-7.,-36.,38.+6.*Toggle);
    Part(Lever,{3.,5.8,3.8},Live?Mint:Gold,Q);
    if(S==Stage::Isolate || (S==Stage::Test && Task))Grip(Lever,-1);
    const bool Sensor=B.solixMeter() || B.dtsuMeter();
    if((Sensor || NamedMeter(B)) && S>=Stage::Place){
        // Use the same DIN slot and P1 seats as the service panel.
        Part(At(3.65,-36.,54.),{5.,12.5,11.1},0xe3e6e9,Q);
        MeterSupport(At(1.15,-36.,54.),Q,ServiceMeterId(B));
    }
    if(S>Stage::Place || (S==Stage::Place && Task)){
        const double Slide=S==Stage::Place && Task==1?1.-Move:0.;
        const auto Meter=At(-.4,-36.,54.)+MeterOffset(Q,ServiceMeterId(B),Slide,26.);
        if(Sensor)
            MeterAssembly(Meter+F*1.55,Q*FQuat(FVector::RightVector,-.5*UE_PI),B.solixMeter(),true,Live);
        else if(NamedMeter(B))
            MeterFace(Meter+F*1.55,Q*FQuat(FVector::RightVector,-.5*UE_PI),B.meterId,Live,1.,true);
        else{
            Part(Meter,{9.3,12.5,11.1},White,Q);
            Part(Meter-F*4.85+Up,{.51,9.,4.6},Graphite,Q);
            Part(Meter-F*5.19+Up,{.22,7.8,3.4},Live?Mint:0x91a99c,Q);
            for(int K:{-1,1})Part(Meter-F*4.76-Up*3.+Side*(K*2.),{.65,2.1,1.24},Iron,Q);
        }
        if(S==Stage::Place && Task==1){
            // The fingertips meet the left shoulder, leaving the indicator
            // strip visible as the back of the case seats on its support.
            const double Edge=Sensor?(B.solixMeter()?4.86:7.5):0.;
            Grip(Meter-F*5.-Side*Edge,-1);
        }
    }
    const bool Unplug=S==Stage::Remove && !Task,Plug=S==Stage::Test && !Task;
    if(S==Stage::Isolate || Unplug || S==Stage::Test || S==Stage::Done){
        const auto Port=At(10.,17.,5.);
        const auto Tip=Port+Side*((Unplug?Move:Plug?1.-Move:0.)*14.);
        Part(Port,{8.,5.7,7.6},Graphite,Q);
        Beam(Tip,Tip+Side*5.4,3.8,Rubber,true);
        Beam(Tip+Side*2.,Tip+Side*3.,4.,Live?Mint:Gold,true);
        const auto Inlet=At(16.,40.,2.1);
        Part(Inlet,{7.5,7.5,4.2},Iron,Q);
        UpgradeLead(Tip+Side*5.3,Tip+Side*15.,At(13.,47.,3.),Inlet,1.25,Graphite);
        if(Plug || Unplug) Grip(Tip+Side*3.,1);
    }
    return true;
}
