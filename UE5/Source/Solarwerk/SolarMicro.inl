// Local mating face shared by the device tail, the travelling connector and
// loose accessories. Out points from the cable gland towards its counterpart.
// Stylised keyed PV housings for the game, dimensions in centimetres.
static double HMSLength(bool Male) { return Male?3.35:4.34; }
static FVector HMSPair(int Pole) { return FVector(.18,.39,.27)*Pole; }

// One coupler half after the original MC4 parts: a domed cap nut with
// twelve flutes, the seam over the seal, a plain barrel with a moulded
// polarity mark, then either the narrow nose between two spring arms or
// the wide shroud with the two latch windows. Face is the mating plane
// and Key points through one spring arm. Stout is the thicker moulding
// of the branch adapters. The compact rack and Y branches retain their
// measured hand positions. Modules use the catalogue length and diameter.
void MC4Half(FVector Face,FVector Out,FVector Key,bool Nose,bool Stout,double Scale,int Collar,int Band,int Polarity,
             bool Catalogue=false,bool Joined=false)
{
    using namespace solarpaint;
    // Registered matt hardware swatches only: nothing here may glint.
    constexpr int Resin=0x202328, Cap=0x111419, Ridge=0x34373a, Bore=0x080a0b, Seal=0x99392a, Mark=0x70747b;
    const double L=Catalogue?solar::connector::shoulder(Nose):HMSLength(Nose);
    const double Nut=Catalogue?solar::connector::diameter-.14:Stout?1.6:1.42;
    const double Body=Stout?1.56:1.31, Flange=Stout?1.71:1.54;
    const double Arm=Catalogue?.73:Stout?.8:.75, Reach=Stout?.745:.89, Lip=Stout?.38:.49;
    const auto Q=FRotationMatrix::MakeFromZX(Out,Key).ToQuat();
    const auto K=Q.RotateVector(FVector::ForwardVector),S=Q.RotateVector(FVector::RightVector);
    auto At=[&](double A){ return Face+Out*(A*Scale); };
    auto Ring=[&](double A,double Z,double D,int Tone){
        Beam(At(A),At(Z),D*Scale,Tone,true);
    };
    // Box on the Key side: thickness towards Key, width across, length along the axis.
    auto Slab=[&](double A,double Radial,double Len,double Thick,double Wide,int Tone,double Sign){
        Part(At(A)+K*(Radial*Sign*Scale),FVector(Thick,Wide,Len)*Scale,Tone,Q);
    };
    // The gasket and domed shoulder sit behind the cap. Individual
    // longitudinal ribs replace three coincident square end faces.
    Ring(Stout?-L-.08:-L,-L+.12,.96,Cap);
    Ring(-L+.08,-L+.3,Nut*.8,Resin);
    const double Gland=Catalogue?2.16:1.5;
    Ring(-L+.26,-L+Gland,Nut,Resin);
    const double RibStart=Stout?.78:.38;
    for(int F=0;F<12;++F){
        const auto Rib=Q*FQuat(FVector::UpVector,F*UE_PI/6.);
        Part(At(-L+(RibStart+Gland-.09)*.5)+Rib.GetAxisX()*((Nut*.5+.005)*Scale),
             FVector(.12,.16,Gland-.09-RibStart)*Scale,Ridge,Rib);
    }
    Ring(-L+Gland-.02,-L+Gland+.1,Body*.86,Cap);
    Ring(-L+Gland+.08,Nose?-Lip+.03:-1.38,Body,Resin);
    if(Catalogue) {
        Ring(-L+Gland+.08,-L+Gland+.26,Body+.3,Ridge);
        Ring(-L+Gland+.26,-L+Gland+.38,Body+.18,Cap);
    }
    if(Band) Ring(-L+Gland+(Catalogue?.42:.19),-L+Gland+(Catalogue?.64:.4),Body+.15,Band);
    if(Polarity){
        // Raised plus or minus on both flanks, clear of the spring arms.
        const double Mid=-(L-Gland-.08+(Nose?Lip:1.38))*.5+(Nose?-.02:.14);
        for(double Flank:{-1.,1.}){
            const auto Spot=At(Mid)+S*(Flank*(Body*.5-.02)*Scale);
            Part(Spot,FVector(.1,.07,.34)*Scale,Mark,Q);
            // Two stubs beside the bar, so no faces of the plus coincide.
            if(Polarity>0) for(double Stub:{-1.,1.})
                Part(Spot+K*(Stub*.11*Scale),FVector(.12,.07,.1)*Scale,Mark,Q);
        }
    }
    // On the free plug the shroud extends beyond the recessed contact.
    // Keep the outside lip at the same mating plane as the closed pair.
    const bool OpenHood=Catalogue && !Nose && !Joined;
    Ring(-Lip,OpenHood?-.31:0.,Flange,Collar?Collar:Resin);
    if(Nose){
        if(!Joined){
            Ring(-.02,1.3,Stout?.81:.84,Cap);
            Ring(1.28,1.42,.7,Cap);
            Ring(1.405,solar::connector::nose,solar::connector::contact,Bore);
            Ring(.12,.28,1.,Seal);
        }
        for(double Sign:{-1.,1.}){
            // The barb is a little wider and deeper than its arm and ends
            // past it, so none of their faces lie in one plane.
            if(!Joined){
                Slab((Reach-.44)*.5,Arm,Reach+.38,.14,.5,Resin,Sign);
                Slab(Reach-.12,Arm+.045,.24,.25,.52,Ridge,Sign);
            }
            Slab(-.24,Arm-.06,.34,.2,.56,Cap,Sign);
        }
    }else{
        const double Hood=Stout?1.6:1.52;
        Ring(-1.4,-1.24,Stout?1.66:1.67,Ridge);
        Ring(-1.28,-Lip+.03,Hood,Resin);
        // The barbs of the spring arms come to rest in these windows.
        for(double Sign:{-1.,1.}){
            Slab(-(Reach-.1),Hood*.5-.035,.5,.16,.54,Bore,Sign);
            if(Joined) Slab(-(Reach-.1),Hood*.5+.047,.26,.086,.36,Ridge,Sign);
            Slab(-(Reach+.26),Arm+.02,.22,.22,.5,Ridge,Sign);
        }
        if(OpenHood){
            constexpr int Sides=16;
            const double Width=Flange*std::tan(UE_PI/Sides);
            for(int I=0;I<Sides;++I){
                const auto LipPose=Q*FQuat(FVector::UpVector,I*2.*UE_PI/Sides);
                Part(At(I%2?-.17:-.182)+LipPose.GetAxisX()*(.65*Scale),
                     FVector(Flange-1.30,Width,.34)*Scale,Resin,LipPose);
            }
            Ring(-.34,-.27,1.08,Bore);
            Ring(-.30,-.18,solar::connector::contact,Mark);
        }else if(!Joined) Ring(-.036,.016,Stout?1.09:1.01,Bore);
    }
}

// Start and return value are the two strain reliefs, not the metal contacts.
// The same mating plane drives both glands, regardless of lead polarity.
FVector PanelMC4(FVector Start,FVector Out,FVector Key,bool Positive,bool Joined,double Scale=1.)
{
    const auto Face=Start+Out*(solar::connector::shoulder(Positive)*Scale);
    const int Pole=Positive?1:-1;
    MC4Half(Face,Out,Key,Positive,false,Scale,0,Positive?0xab4231:0x8597ae,Pole,true,Joined);
    if(Joined) MC4Half(Face,-Out,Key,!Positive,false,Scale,0,0,Pole,true,true);
    return Start+Out*(solar::connector::mated*Scale);
}

void HMSConnector(FVector Face,FVector Out,FVector Up,bool Male,bool Positive,int Status=0)
{
    MC4Half(Face,Out,Up,Male,false,1.,Status,Positive?0xa63728:0x9ca3a9,Positive?1:-1);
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
