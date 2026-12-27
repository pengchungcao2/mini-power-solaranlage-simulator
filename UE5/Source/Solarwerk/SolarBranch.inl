// Flexible adapter geometry. Both bodies are independent, with opposite
// keyed couplings. The mating plane is shared by the drawing and picking.
// The short lengths are scaled for the close-up and the accessory tray.
static constexpr double YCommonReach=7.8;
static constexpr double YJacketJoin=13.7;

void YHousing(FVector Face,FQuat Q,double Direction,bool Male,double Scale,int Status=0)
{
    using namespace solarpaint;
    constexpr int Resin=0x202327,Cap=0x111315,Grip=0x34383c;
    const auto Out=Q.RotateVector(FVector::UpVector)*Direction;
    const auto Side=Q.RotateVector(FVector::ForwardVector);
    const auto Top=Q.RotateVector(FVector::RightVector);
    auto Ring=[&](double A,double Z,double D,int Tone){
        Beam(Face+Out*(A*Scale),Face+Out*(Z*Scale),D*Scale,Tone,true);
    };
    const double L=HMSLength(Male);
    // Black compression nut with longitudinal flutes and a recessed seam.
    Ring(-L-.08,-L+.29,1.3,Cap);
    Ring(-L+.23,-L+1.54,1.67,Resin);
    for(double S:{-1.,1.})for(double T:{-1.,1.}){
        const auto Rib=Face+(Side*(S*.42)+Top*(T*.71))*Scale;
        Beam(Rib-Out*((L-.44)*Scale),Rib-Out*((L-1.42)*Scale),.14*Scale,Grip,true);
    }
    Ring(-L+1.46,-L+1.72,1.32,Cap);
    Ring(-L+1.69,-.32,1.56,Resin);
    Ring(-.38,0.,1.71,Status?Status:Resin);
    if(Male){
        Ring(-.02,1.43,.81,Cap);
        Ring(.13,.29,1.03,0x99392a);
        Ring(1.41,1.46,.49,0x08090a);
        for(double S:{-1.,1.}){
            const auto Tab=Face+Side*(S*.86*Scale);
            Part(Tab-Out*(.12*Scale),FVector(.18,.58,1.6)*Scale,Grip,Q);
            Part(Tab+Out*(.63*Scale),FVector(.34,.58,.23)*Scale,Resin,Q);
        }
    }else{
        // Recesses for the spring ears, distinct from the projecting nose.
        Ring(-2.39,-2.16,1.66,Grip);
        for(double S:{-1.,1.}){
            const auto Lip=Face+Side*(S*.79*Scale);
            Part(Lip-Out*(.88*Scale),FVector(.19,.62,1.13)*Scale,Cap,Q);
            Part(Lip-Out*(.18*Scale),FVector(.34,.72,.28)*Scale,Grip,Q);
        }
        Ring(-.035,.035,1.09,0x08090a);
    }
}

void YConnector(FVector Origin,FQuat Rotation,int Inputs,int Polarity,double Scale=1.)
{
    using namespace solarpaint;
    if((Inputs!=2 && Inputs!=3) || Scale<=0.) return;
    const bool Male=Polarity<0;
    const auto Axis=Rotation.RotateVector(FVector::UpVector);
    const auto Point=[&](double X,double Y,double Z){
        return Origin+Rotation.RotateVector(FVector(X,Y,Z)*Scale);
    };
    const auto Barrel=[&](double A,double Z,double D,int Tone){
        Beam(Point(0.,0.,A),Point(0.,0.,Z),D*Scale,Tone,true);
    };
    // A single, short, black pigtail leaves the moulded junction.
    YHousing(Point(0.,0.,-YCommonReach),Rotation,-1.,!Male,Scale);
    Barrel(-YCommonReach+HMSLength(!Male)-.1,-1.45,.65,Rubber);
    Barrel(-1.59,-.76,1.29,0x191b1c);
    Barrel(-.96,-.36,1.65,0x202326);
    Barrel(-.56,.09,1.95,0x202326);
    const double Width=Inputs==2?2.16:2.79;
    Barrel(-.17,1.93,Width,0x222528);
    Barrel(1.86,2.09,Width+.09,0x16181a);
    // A small raised mark is readable both in the tray and in a cutaway.
    for(double T:{-1.,1.}){
        const auto Mark=Point(0.,T*Width*.5,.92);
        Part(Mark,FVector(.93,.09,.19)*Scale,White,Rotation);
        if(Polarity>0)Part(Mark,FVector(.19,.09,.93)*Scale,White,Rotation);
    }
    const double Spread=solar::routing::BranchPair::fan(Inputs);
    for(int K=0;K<Inputs;++K){
        const double Sign=2.*K/(Inputs-1)-1.;
        const auto Pin=Point(Sign*Spread,0.,solar::routing::BranchPair::armReach);
        const auto Root=Point(Sign*(Inputs==2?.43:.83),0.,2.);
        const auto Boot=Pin-Axis*(HMSLength(Male)*Scale);
        // Stranded insulated leads bow out from the overmould and run
        // parallel again immediately before the ribbed glands.
        SolixCurve(Root,Root+Axis*(1.9*Scale),Boot-Axis*(1.68*Scale),Boot,.61*Scale,Rubber,5);
        YHousing(Pin,Rotation,1.,Male,Scale);
        // Permanent polarity bands stay visible when the moving collar seats.
        Beam(Boot+Axis*(.28*Scale),Boot+Axis*(.72*Scale),1.72*Scale,
             Polarity>0?0xba372b:0x596672,true);
    }
}
