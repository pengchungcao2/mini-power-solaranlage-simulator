// Local mating face shared by the device tail, the travelling connector and
// loose accessories. Out points from the cable gland towards its counterpart.
// Stylised keyed PV housings for the game, dimensions in centimetres.
static double HMSLength(bool Male) { return Male?3.35:4.34; }
static FVector HMSPair(int Pole) { return FVector(.18,.39,.27)*Pole; }

void HMSConnector(FVector Face,FVector Out,FVector Up,bool Male,bool Positive,int Status=0)
{
    using namespace solarpaint;
    constexpr int Resin=0x202328, Sleeve=0x111419, Ridge=0x34373a;
    const double L=HMSLength(Male);
    auto Ring=[&](double A,double Z,double D,int Tone){
        Beam(Face+Out*A,Face+Out*Z,D,Tone,true);
    };
    Ring(-L,-L+.49,1.08,Sleeve);
    Ring(-L+.45,-L+1.65,1.46,Resin);
    for(int K=0;K<3;++K)Ring(-L+.49+K*.38,-L+.69+K*.38,1.61,Ridge);
    Ring(-L+1.61,-.3,1.31,Resin);
    Ring(-L+1.69,-L+1.9,1.46,Positive?0xa63728:0x9ca3a9);
    Ring(-.49,0.,1.54,Status?Status:Resin);
    if(Male){
        Ring(0.,1.383,.84,Sleeve);
        Ring(.52,.72,.95,Ridge);
        Ring(1.38,1.4,.46,Resin);
        for(double K:{-1.,1.}){
            const auto Tab=Face+Up*(K*.81);
            Beam(Tab-Out*.67,Tab+Out*.83,.2,Resin);
            Beam(Tab+Out*.65,Tab+Out*.89,.29,Ridge);
        }
    }else{
        Ring(-1.28,-.48,1.52,Sleeve);
        Ring(-1.38,-1.23,1.67,Ridge);
        // The receiving slot and the two shoulders line up with the latch
        // fingers. The stop collar stays on the original interaction plane.
        for(double K:{-1.,1.}){
            const auto Tab=Face+Up*(K*.81);
            Beam(Tab-Out*1.17,Tab-Out*.87,.32,Ridge);
        }
        Ring(-.036,.016,1.01,Sleeve);
    }
}

void HMSLink(const solar::Build& B,int Slot,double Gap,int Status=0)
{
    using namespace solarpaint;
    const auto Jack=solar::routing::hmsTail(B,Slot);
    const auto Out=FVector::RightVector*Jack.sign();
    const auto Up=(P(B.unitAt(0.,0.,1.))-P(B.unitAt(0.,0.,0.))).GetSafeNormal();
    const double Lift=UpgradeStack(B,0);
    const auto Tie=P(Jack.tie(B,Lift));
    const double Post=B.unitAnchor().face==solar::Face::Facade?22.8:18.9;
    const auto Clamp=P(B.unitAt(Post,Jack.offset+Jack.sign()*16.,Jack.level()-12.1+Lift));
    Beam(Clamp,Tie,1.08,Iron);
    Beam(Tie-Up*.69,Tie+Up*.69,1.73,Graphite,true);
    for(int Pole:{-1,1}){
        const auto End=P(Jack.at(B,Pole,Gap,Lift));
        HMSConnector(End,-Out,Up,Pole<0,Pole>0,Status);
        const auto Tail=End+Out*HMSLength(Pole<0);
        const auto Anchor=Tie+HMSPair(Pole);
        // Slack stays behind the housing and terminates on the same pair
        // of cable centres that the static run uses, even during insertion.
        UpgradeLead(Tail,Tail+Out*2.35,Anchor+Up*4.,Anchor,.62,Pole>0?0x982e23:Rubber);
    }
}
