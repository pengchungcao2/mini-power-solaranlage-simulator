// Flexible adapter geometry. Both bodies are independent, with opposite
// keyed couplings. The mating plane is shared by the drawing and picking.
// The short lengths are scaled for the close-up and the accessory tray.
static constexpr double YCommonReach=7.8;
static constexpr double YJacketJoin=13.7;

void YHousing(FVector Face,FQuat Q,double Direction,bool Male,double Scale,int Status=0,int Polarity=0)
{
    // Same coupler as on the device leads, in the thicker adapter moulding.
    MC4Half(Face,Q.RotateVector(FVector::UpVector)*Direction,Q.RotateVector(FVector::ForwardVector),
            Male,true,Scale,Status,0,Polarity);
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
    YHousing(Point(0.,0.,-YCommonReach),Rotation,-1.,!Male,Scale,0,Polarity);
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
        YHousing(Pin,Rotation,1.,Male,Scale,0,Polarity);
        // Permanent polarity bands stay visible when the moving collar seats.
        Beam(Boot+Axis*(.28*Scale),Boot+Axis*(.72*Scale),1.72*Scale,
             Polarity>0?0xba372b:0x596672,true);
    }
}
