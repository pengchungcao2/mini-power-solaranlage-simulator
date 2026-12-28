// Inside Panel, in laminate coordinates (cm). TS4-A-O 725 W datasheet
// 002-00216-00 rev 1.3 and installation manual 002-00240-00 pp. 14–16.
// The same long flange is at the top in landscape and on the side in
// portrait. This bay lies between the split boxes and the nearest rail.
const double RimX=(Portrait?W:H)*.5,ClipTop=RimX-.7,Outlet=ClipTop-13.97;
constexpr double MidY=25.,HalfWidth=13.84*.5,NearZ=-1.52,FarZ=NearZ-2.29;
constexpr int Resin=0x23252a,Lip=0x111217,Cover=0x34363c,Spring=0xb3b6ba;
auto Tab=[&](double X,double Y,double Z,double A,double L,double D,int Tone){
    if(Portrait) Plate(Y,-X,Z,L,A,D,Tone);
    else Plate(X,Y,Z,A,L,D,Tone);
};
auto Shell=[&](double Low,double High,double Half,double Z,double DepthZ,double Radius,int Tone){
    const double CX=.5*(Low+High);
    Tab(CX,MidY,Z,High-Low,2.*(Half-Radius),DepthZ,Tone);
    for(double Side:{-1.,1.}){
        Tab(CX,MidY+Side*(Half-.5*Radius),Z,High-Low-2.*Radius,Radius,DepthZ,Tone);
        for(double X:{Low+Radius,High-Radius}){
            const double Y=MidY+Side*(Half-Radius);
            Beam(Local(X,Y,Z-.5*DepthZ),Local(X,Y,Z+.5*DepthZ),2.*Radius,Tone,true);
        }
    }
};
const double BottomX=Outlet+.48,TopX=ClipTop-2.86;
Shell(BottomX,TopX,HalfWidth,(FarZ+NearZ)*.5,1.93,1.14,Lip);
Shell(BottomX+.19,TopX-.17,HalfWidth-.22,NearZ-.13,.12,.92,Resin);
Shell(BottomX+.19,TopX-.17,HalfWidth-.22,FarZ+.09,.18,.92,Cover);
// The 30 mm frame uses the reversed clip orientation. The yellow model
// label faces the laminate per 002-00218-00 §1. Leave the opposite face
// dark, with its moulded rim. No decal or fastener on the active glass.
Tab(BottomX+1.97,MidY+3.09,NearZ-.035,1.56,4.23,.07,0xf5d614);
Tab(BottomX+.94,MidY+3.09,NearZ-.035,.5,4.23,.07,White);
for(int J=-5;J<=5;++J)
    Beam(Local(BottomX+4.15,MidY+J-.85,FarZ),Local(TopX-.87,MidY+J+.85,FarZ),.069,Resin);
const double Fold=RimX-B.flange()-.10;
for(double Sign:{-1.,1.}){
    const double Y=MidY+Sign*3.86;
    Tab(TopX+.38,Y,-2.14,1.08,2.95,1.06,Resin);
    // The U wraps the inner edge of the return flange at -1.50 … -1.28.
    for(double Z:{-1.58,-1.2}) Tab(.5*(ClipTop+Fold),Y,Z,ClipTop-Fold,2.85,.16,Spring);
    Tab(Fold,Y,-1.39,.17,2.85,.54,Spring);
    Tab(.5*(ClipTop+Fold),Y,-1.69,1.56,1.64,.08,Iron);
    for(double Slot:{-.31,.31}) Tab(ClipTop-.82,Y+Slot,-1.75,.87,.13,.06,Dark);
}
Tab(Outlet+.25,MidY,-2.63,.5,10.48,1.48,Resin);

// Seen from the label side the four glands are IN−, IN+, OUT−, OUT+.
// Keep the factory pair above the output return so the two harnesses
// cross at different depths. The striped collars mark mated MC4 plugs.
auto Plug=[&](FVector Start,FVector Axis,int Band){
    auto Sleeve=[&](double A,double Z,double D,int Tone){
        Beam(Start+Axis*A,Start+Axis*Z,D,Tone,true);
    };
    Sleeve(0.,8.5,1.12,Dark);
    for(double A:{.25,6.85}) Sleeve(A,A+1.4,1.39,Rubber);
    Sleeve(2.,5.42,1.35,Resin);
    Sleeve(5.42,5.88,1.44,Band);
    Sleeve(5.88,6.33,1.28,Dark);
};
for(int Pole:{-1,1}){
    const int Band=Pole>0?0xab4231:0x8597ae;
    const double InY=MidY+(Pole>0?2.77:4.62),OutY=InY-3.7;
    for(double Y:{InY,OutY}){
        Beam(Local(Outlet+.13,Y,-2.63),Local(Outlet-.70,Y,-2.63),1.11,Lip,true);
        Tab(BottomX+.91,Y,FarZ-.014,.12,.71,.036,Spring);
        if(Pole>0)Tab(BottomX+.91,Y,FarZ-.014,.71,.12,.036,Spring);
    }
    auto Prev=Factory[Pole>0?1:0];
    auto Lead=[&](double X,double Y,double Z){
        const auto Next=Local(X,Y,Z);
        Beam(Prev,Next,.61,Rubber,true);
        Prev=Next;
    };
    const double X=Pole>0?4.5:-5.8;
    Lead(X+Pole*4.5,Pole*7.,-1.31);
    for(int K=1;K<=5;++K){
        const double A=K*UE_PI/10.;
        Lead(X+Pole*4.5*(1.-std::sin(A)),Pole*7.+4.5*(1.-std::cos(A)),-1.31);
    }
    Lead(X,12.4,-1.46);
    Plug(Prev,Local(X,13.4,-1.46)-Prev,Band);
    Prev=Local(X,20.9,-1.46);
    Lead(X,InY-4.5,-1.53);
    for(int K=1;K<=5;++K){
        const double A=K*UE_PI/10.;
        Lead(X+4.5*(1.-std::cos(A)),InY-4.5*(1.-std::sin(A)),-1.53);
    }
    Lead(Outlet-5.,InY,-2.63);
    Lead(Outlet-.59,InY,-2.63);

    // One broad return per long output lead. Join the centre of the
    // existing string jacket without moving the metered route or its pins.
    Prev=Local(Outlet-.59,OutY,-2.63);
    Lead(Outlet-8.,OutY,-3.39);
    Lead(-26.,OutY,-3.39);
    const double Radius=OutY-15.;
    for(int K=1;K<=10;++K){
        const double A=K*UE_PI/10.;
        Lead(-26.-Radius*std::sin(A),15.+Radius*std::cos(A),-3.39);
    }
    const double ReturnY=30.-OutY;
    Lead(-23.,ReturnY,-3.39);
    Plug(Prev,Local(-22.,ReturnY,-3.39)-Prev,Band);
    Prev=Local(-14.5,ReturnY,-3.39);
    Lead(Pole>0?1.7:-5.4,ReturnY,-3.39);
    Lead(Pole>0?2.: -2.4,3.2,-3.91);
    Lead(Pole*.5,0.,B.panelSite(I)==solar::Site::Fence?-1.:-5.);
}
