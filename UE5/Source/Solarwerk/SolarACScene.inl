// Common recessed insert for the close-up, facade, room wall and floor.
// The keyed frame carries both the round holes and the spring contacts.
// The outdoor enclosure follows the MENNEKES 10118 hinged-cover layout.
void ACInsert(FVector Mouth,FQuat InsertPose,bool Detail)
{
    using namespace solarpaint;
    constexpr int Case=0xc8cdcd,Faceplate=0xe6e8df,Edge=0x798487,Seal=0x30383c,Nickel=0xc7c6ba;
    const auto In=InsertPose.GetAxisX();
    const auto Key=InsertPose*FQuat(FVector::ForwardVector,UE_PI*.25);
    auto Axis=[&](double X){return Mouth+In*X;};
    auto InsertRing=[&](double X,double D,double Inner,double Outer,int Ink)
    {
        const int N=Detail?36:20;
        const double W=2.*Outer*std::tan(UE_PI/N);
        for(int J=0;J<N;++J)
        {
            const auto Segment=InsertPose*FQuat(FVector::ForwardVector,2.*UE_PI*J/N);
            // Stagger the end faces by 0.1 mm at overlapping corners.
            Part(Axis(X+(J%2?.01:0.))+Segment.GetAxisY()*((Inner+Outer)*.5),FVector(D,Outer-Inner,W),Ink,Segment);
        }
    };
    InsertRing(.70,1.3,2.12,3.27,Case);
    InsertRing(-.035,.18,solar::connector::lipRadius,2.49,Seal);
    if(Detail) InsertRing(-.12,.16,2.09,2.25,Iron);
    Beam(Axis(.89),Axis(1.32),4.24,Faceplate,true);
    for(double Side:{-1.,1.})
    {
        const auto Contact=Key.GetAxisY()*(Side*solar::connector::pinPitch*.5);
        Beam(Axis(.83)+Contact,Axis(.92)+Contact,.78,Edge,true);
        Beam(Axis(solar::connector::opening)+Contact,Axis(.85)+Contact,solar::connector::bore,Graphite,true);
        const auto Spring=Key.GetAxisZ()*Side;
        Part(Axis(.36)+Spring*2.,FVector(1.14,.66,.29),Nickel,Key);
        Part(Axis(.50)+Spring*1.85,FVector(.61,.60,.09),Alloy,Key);
        // The chamfer at the mouth joins the retaining clip to the insert.
        Part(Axis(-.115)+Spring*1.93,FVector(.19,.62,.20),Nickel,Key);
    }
    Beam(Axis(.81),Axis(.92),.46,Iron,true);
    Part(Axis(.80),FVector(.05,.34,.06),Nickel,InsertPose);
}

// Keep the strain relief, earth strips and pins rigidly attached to the
// mouse-controlled grip. Return the actual cable exit for the service loop.
FVector ACPlug(FVector Mouth,FQuat InsertPose,double Travel,bool Detail)
{
    using namespace solarpaint;
    constexpr int Seal=0x30383c,Boot=0x242a30,Flute=0x40484c,Nickel=0xc7c6ba,Amber=0xe89139;
    const auto In=InsertPose.GetAxisX();
    const auto Key=InsertPose*FQuat(FVector::ForwardVector,UE_PI*.25);
    auto Axis=[&](double X){return Mouth+In*(X-Travel);};
    auto Barrel=[&](double A,double C,double Dia,int Ink){Beam(Axis(A),Axis(C),Dia,Ink,true);};
    Barrel(-.82,.66,solar::connector::plugRadius*2.,Boot);
    Barrel(.62,solar::connector::carrier,3.43,Seal);
    for(double Side:{-1.,1.})
    {
        const auto Contact=Key.GetAxisY()*(Side*solar::connector::pinPitch*.5);
        const auto Spring=Key.GetAxisZ()*Side;
        // The hidden part of each pin stops at the dark bore. On insertion
        // no nickel nose or collar may reappear through the rear casing.
        const double Visible=Travel+solar::connector::opening+.01;
        Beam(Axis(.68)+Contact,Axis(.80)+Contact,.70,Iron,true);
        constexpr double End=solar::connector::pinTip-solar::connector::pinDiameter*.5;
        Beam(Axis(.75)+Contact,Axis(std::min(Visible,End))+Contact,solar::connector::pinDiameter,Nickel,true);
        if(Visible>End) Ellipsoid(Axis(End)+Contact,FVector(solar::connector::pinDiameter),Nickel);
        Part(Axis(.13)+Spring*1.76,FVector(1.07,.68,.14),Alloy,Key);
        Part(Axis(.66)+Spring*1.54,FVector(.12,.66,.48),Alloy,Key);
    }
    Barrel(-.82,-.22,4.52,Graphite);
    Barrel(-3.55,-.77,4.08,Seal);
    Barrel(-1.29,-1.07,4.21,Boot);
    Barrel(-3.75,-3.58,4.22,Amber);
    Barrel(-7.74,-3.48,3.73,Boot);
    Barrel(-7.83,-7.39,3.87,Graphite);
    if(Detail)
    {
        for(int J=0;J<14;++J)
        {
            const double A=J*2.*UE_PI/14.;
            const auto Rib=InsertPose.RotateVector(FVector(0.,1.78*std::cos(A),1.78*std::sin(A)));
            Beam(Axis(-7.28)+Rib,Axis(-4.08)+Rib,.45,Flute,true);
        }
        const auto Grip=Axis(-2.37);
        const auto Side=InsertPose.GetAxisY();
        Beam(Grip+Side*1.94,Grip+Side*2.1,.91,Graphite,true);
        Beam(Grip+Side*2.09,Grip+Side*2.17,.62,Alloy,true);
        Part(Grip+Side*2.18,FVector(.38,.05,.083),Rubber,InsertPose);
        for(double Sign:{-1.,1.})
        {
            Part(Grip+Side*2.18+InsertPose.GetAxisZ()*(Sign*.115),FVector(.083,.05,.147),Rubber,InsertPose);
            Part(Axis(-2.34)+Side*(Sign*1.84)+InsertPose.GetAxisZ()*.77,FVector(1.76,.18,.12),Flute,InsertPose);
        }
    }
    Barrel(-10.92,-7.71,1.33,Graphite);
    for(int K=0;K<7;++K)
    {
        const double X=-7.8-K*.42;
        Barrel(X-.25,X,2.68-K*.19,Boot);
    }
    return Axis(-10.84);
}

// An isolated, shallow close-up keeps the plug and the drag target aligned
// on every roof, storey and camera orbit. The same socket is also used on
// the house after commissioning. All dimensions below are visual details.
void ACAssembly(FVector Origin,double Slide,double Test,bool Service,bool Detail,bool Failed=false)
{
    using namespace solarpaint;
    constexpr int Case=0xc8cdcd,Faceplate=0xe6e8df,Edge=0x798487,Seal=0x30383c;
    constexpr int Boot=0x242a30,Flute=0x40484c,Nickel=0xc7c6ba,Amber=0xe89139;
    constexpr int Pilot=0x4fe9b6;
    auto At=[&](double X,double Y,double Z){return Origin+FVector(X,Y,Z);};
    auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Ink)
    {
        Part(At(X,Y,Z),FVector(D,W,H),Ink);
    };
    auto Pin=[&](double X,double End,double Y,double Z,double Dia,int Ink)
    {
        Beam(At(X,Y,Z),At(End,Y,Z),Dia,Ink,true);
    };
    auto Post=[&](double X,double Y,double Z,double End,double Dia,int Ink)
    {
        Beam(At(X,Y,Z),At(X,Y,End),Dia,Ink,true);
    };
    auto Wire=[&](FVector Start,FVector First,FVector Last,FVector End,double Dia,int Ink)
    {
        const int N=Detail?20:7;
        auto Prev=Start;
        for(int I=1;I<=N;++I)
        {
            const double T=double(I)/N,U=1.-T;
            const auto Next=Start*(U*U*U)+First*(3.*U*U*T)+Last*(3.*T*T*U)+End*(T*T*T);
            Beam(Prev,Next,Dia,Ink,true);
            if(I<N) Ellipsoid(Next,FVector(Dia),Ink);
            Prev=Next;
        }
    };
    const int State=Failed?OutlineError:Slide<1.?0x4c585c:Test<.7?Gold:Pilot;
    if(Service)
    {
        // A professional handoff is a sealed interlock, without household
        // contacts or an opened switchboard. Its handle uses the same axis.
        Block(0.,-7.5,0.,250.,2.8,130.,0xe9ded2);
        Block(-10.,-5.7,0.,27.,1.,11.,Iron);
        Block(-10.,-3.8,0.,26.,3.4,11.3,Graphite);
        Block(-10.,-2.2,0.,25.7,.58,11.05,Edge);
        Block(-10.,-1.9,0.,25.1,.4,10.5,Case);
        Block(-11.5,-1.62,0.,17.65,.3,4.52,Iron);
        Block(-11.5,-1.44,0.,16.8,.26,3.8,Graphite);
        for(double S:{-1.,1.})
        {
            Pin(-19.7,-3.3,-1.27,S*1.52,.26,Nickel);
            for(double X:{-21.7,1.7})
            {
                Beam(At(X,-1.78,S*4.25),At(X,-1.43,S*4.25),.59,Iron,true);
                Block(X,-1.4,S*4.25,.42,.09,.08,Graphite);
                Block(X,-1.4,S*4.25,.08,.09,.42,Graphite);
            }
        }
        // Raised open/closed marks. No live terminals are exposed.
        const double Open=-solar::acview::gripDistance(0.);
        const double Closed=-solar::acview::gripDistance(1.);
        Beam(At(Open,-1.8,3.58),At(Open,-1.52,3.58),1.45,Graphite,true);
        Beam(At(Open,-1.49,3.58),At(Open,-1.44,3.58),.96,Case,true);
        Block(Closed,-1.61,3.58,.27,.25,1.4,Graphite);
        Block(-11.5,-1.57,-3.42,15.4,.28,.73,Seal);
        if(Slide>.001) Block(Open-1.5+7.3*Slide,-1.38,-3.42,14.6*Slide,.14,.42,Slide>=1.?State:Amber);
        for(double X:{-18.,-4.})
        {
            Post(X,-4.,-5.4,-6.43,2.1,Iron);
            Post(X,-4.,-6.43,-7.22,1.86,Seal);
            Post(X,-4.,-7.22,-30.,1.28,Boot);
            for(int K=0;K<3;++K) Post(X,-4.,-7.2-K*.43,-7.45-K*.43,1.71,Flute);
        }
        Beam(At(0.,-1.87,0.),At(0.,-.43,0.),2.9,Seal,true);
        Beam(At(0.,-.43,0.),At(0.,-.31,0.),2.47,Nickel,true);
        Beam(At(0.,-.31,0.),Origin,2.21,State,true);
        Ellipsoid(At(0.,-.02,0.),FVector(2.07,.42,2.07),State);
        const double X=-solar::acview::gripDistance(Slide);
        Block(X,-.96,0.,3.83,.9,2.59,Flute);
        Block(X,-.28,0.,3.96,1.49,5.,Graphite);
        Block(X,.21,0.,3.64,1.14,4.8,Amber);
        for(int J=-2;J<=2;++J) Block(X+.56*J,.83,0.,.26,.28,4.37,0xf2ab4c);
        return;
    }
    // A surface-mounted weather cover with a real recess in the centre.
    auto Shell=[&](double X,double D,double W,double H,double Radius,int Ink)
    {
        Block(X,0.,0.,D,W,H-2.*Radius,Ink);
        for(double S:{-1.,1.})
        {
            Block(X,0.,S*(H-Radius)*.5,D,W-2.*Radius,Radius,Ink);
            for(double T:{-1.,1.}) Pin(X-D*.5,X+D*.5,T*(W*.5-Radius),S*(H*.5-Radius),2.*Radius,Ink);
        }
    };
    if(Detail) Block(6.7,0.,0.,3.,260.,160.,0xe6dfd0);
    else Block(6.26,0.,0.,2.2,9.3,9.65,Edge);
    Shell(4.96,.5,8.52,8.81,.73,Seal);
    Shell(3.21,3.18,8.86,9.12,.81,Case);
    Shell(1.58,.23,8.72,8.98,.8,Iron);
    Shell(1.45,.30,8.56,8.82,.74,Faceplate);
    if(Detail)
    {
        for(double S:{-1.,1.})
        {
            Block(.86,S*3.49,0.,1.34,1.69,6.53,Faceplate);
            Block(.86,0.,S*3.56,1.34,7.2,1.72,Faceplate);
            for(double T:{-1.,1.})
            {
                Pin(.17,1.64,T*3.48,S*3.49,1.6,Faceplate);
                Pin(.12,.22,T*3.48,S*3.49,.78,Edge);
                Pin(.07,.14,T*3.48,S*3.49,.57,Alloy);
                Block(.061,T*3.48,S*3.49,.04,.39,.083,Iron);
                Block(.061,T*3.48,S*3.49,.04,.083,.39,Iron);
            }
        }
    }
    ACInsert(Origin,FQuat::Identity,Detail);
    // Spring-loaded flap pivots down onto the moulded plug after seating.
    const double Angle=Slide<1.?-8.:-8.+20.*std::clamp(Test*3.5,0.,1.);
    const auto Hinge=At(.08,0.,4.1);
    const auto Swing=FRotator(Angle,0.,0.).Quaternion();
    Beam(Hinge-FVector::RightVector*4.,Hinge+FVector::RightVector*4.,.96,Iron,true);
    for(double S:{-1.,1.})
    {
        Block(.67,S*3.05,4.15,1.55,1.28,.85,Seal);
        Beam(At(.08,S*2.26,4.1),At(.08,S*3.74,4.1),1.28,Edge,true);
    }
    auto Flap=[&](double X,double Y,double Z,double D,double W,double H,int Ink)
    {
        Part(Hinge+Swing.RotateVector({X,Y,Z}),FVector(D,W,H),Ink,Swing);
    };
    Flap(-3.73,0.,0.,7.53,7.87,.50,Edge);
    Flap(-3.73,0.,.23,7.23,7.55,.28,Case);
    Flap(-7.53,0.,.05,.48,7.83,.72,Seal);
    if(Detail)
    {
        Flap(-7.83,0.,.29,.77,3.74,.34,Edge);
        for(double S:{-1.,1.})
        {
            Flap(-3.72,S*3.48,-.29,6.88,.27,.41,Seal);
            Flap(-3.67+S*3.4,0.,-.29,.26,7.,.41,Seal);
        }
    }
    // The outlet's feed disappears into clipped rigid conduit above the box.
    Post(3.78,0.,4.15,5.31,2.47,Iron);
    Post(3.78,0.,5.29,5.93,2.26,Case);
    Post(3.78,0.,5.89,Detail?30.:12.3,1.86,White);
    if(!Detail) Pin(3.76,7.53,0.,12.32,1.86,White);
    Block(Detail?4.63:5.74,0.,8.21,Detail?1.17:3.46,2.24,1.04,Case);
    Post(3.78,0.,7.83,8.61,2.14,Edge);
    // Rigid pin carrier with rounded nickel pins, a grip collar and a
    // flexible strain relief. Nothing translates independently of the plug.
    const auto Tail=ACPlug(Origin,FQuat::Identity,solar::acview::gap(Slide),Detail);
    if(Detail)
    {
        // A little slack leaves the frame as the player advances the grip.
        Wire(Tail,Tail-FVector::ForwardVector*7.,At(-34.,-.4,-11.+8.*Slide),At(-48.,-1.,-5.),1.08,Boot);
    }
    else
    {
        // The long run is concealed in the building. Only the service loop
        // and its wall gland remain visible on the occupied facade.
        Wire(Tail,At(-19.,0.,0.),At(-16.,0.,-15.),At(-8.,0.,-15.),1.08,Boot);
        Wire(At(-8.,0.,-15.),At(-3.,0.,-15.),At(.3,0.,-14.),At(3.1,0.,-14.),1.08,Boot);
        Pin(3.,4.7,0.,-14.,2.,Iron);
        Pin(4.5,7.53,0.,-14.,3.41,Case);
    }
}

// Only the two visible ends of the game’s concealed AC route are modelled.
// The equipment lead follows the plinth even on a sloped roof or a facade.
void ACEquipmentLead(const solar::Build& B)
{
    using namespace solarpaint;
    const int Id=B.unit;
    const bool Mounted=B.unitAnchor().face==solar::Face::Facade;
    auto At=[&](double X,double Y,double Z){return P(B.unitAt(X,Y,Z));};
    constexpr int Jacket=0x242a30;
    if(const auto* Model=B.labModel();Model && std::string_view(Model->key)=="sf4000mixpro")
    {
        TrialACLead(B,*Model,8.,0.);
        return;
    }
    if(Id==0 || Id==1 || Id==17 || Id==solar::bdm600x || Id==solar::hms400 || (Id==6 && solar::trialac::connected(B)))
    {
        // The microinverter lead already ends in a gland at the mounting foot.
        const auto End=Mounted?At(25.,16.,4.18):At(14.,16.,-1.72);
        const auto Start=At(14.,16.,4.18);
        Beam(Start,End,1.08,Jacket,true);
        Beam(End,End+(Start-End).GetSafeNormal()*2.9,2.07,Iron,true);
        return;
    }
    const double Lift=UpgradeStack(B,0);
    const bool Rear=Id==7 || Id==16;
    const double Side=Id==3 || Id==7 || Id==solar::Flow2400::id?-1.:1.;
    double X=0.,Y=0.,Z=0.;
    switch(Id)
    {
        case 2: X=6.75; Y=23.9; Z=19.65+26.25*.692; break;
        case 4: X=9.55; Y=23.9; Z=15.65+33.85*.847; break;
        case 3: X=3.9; Y=-19.55; Z=19.65+17.31+4.25; break;
        case 5: case 6: X=-2.83; Y=26.91; Z=(Id==5?15.65:5.15)+18.36+11.; break;
        case 7: case 16: {
            const auto Socket=StreamSocket(Id);
            X=Socket.X; Y=Socket.Y; Z=(Id==7?9.65:8.)+Socket.Z;
            break;
        }
        case solar::Sun500::id: case solar::Sun500::pro:
            X=solar::Sun500::gridX; Y=solar::Sun500::gridY; Z=solar::Sun500::base+solar::Sun500::gridZ; break;
        case solar::Flow2400::id:
            X=solar::Flow2400::gridX; Y=solar::Flow2400::gridY; Z=solar::Flow2400::base+solar::Flow2400::gridZ; break;
        default: return;
    }
    Z+=Lift;
    const auto Start=At(X,Y,Z);
    const auto Axis=At(X+(Rear?1.:0.),Y+(Rear?0.:Side),Z)-Start;
    const auto Exit=Start+Axis*(Rear?2.36:3.82);
    Beam(Start-Axis*.28,Exit,2.78,Graphite,true);
    Beam(Exit-Axis*.66,Exit,2.86,0xe89139,true);
    const bool SideRack=Id==3 || Id==5 || Id==6 || solar::Sun500::supports(Id) || Id==solar::Flow2400::id;
    // Keep the entire turn outside the fixed posts, including the rear
    // nut and the foot. The previous loop crossed from y=32 to y=12.
    const double Back=21.44,Track=Side*(SideRack?22.8:12.35);
    const auto Down=At(Back,Track,Z-8.);
    if(SideRack){
        const auto Corner=At(Back,Side*(std::abs(Y)+4.8),Z-1.);
        UpgradeLead(Exit,Exit+Axis*6.,Corner+Axis*5.,Corner,1.08,Jacket);
        UpgradeLead(Corner,Corner-Axis*5.,At(Back,Track,Z-.5),Down,1.08,Jacket);
    }else UpgradeLead(Exit,Exit+Axis*5.8,At(Back,Track,Z+.5),Down,1.08,Jacket);
    const double Foot=Mounted?5.:2.;
    Beam(Down,At(Back,Track,Foot),1.08,Jacket,true);
    for(double H=Foot+4.;H<Z-8.;H+=26.)
    {
        Beam(At(Back,Track,H-.77),At(Back,Track,H+.77),1.78,Iron,true);
        Beam(At(Back,Track,H),At(Mounted?22.8:18.9,Side*16.,H),1.3,Iron);
    }
    if(Mounted) Beam(At(Back,Track,Foot),At(25.,Track,Foot),2.06,Iron,true);
    else Beam(At(Back,Track,Foot),At(Back,Track,-1.72),2.06,Iron,true);
}

// The trial cabinet has its own grid branch. Use its existing AC port,
// never the host's DC sockets or the covered outlet of the MS-A2.
void TrialACLead(const solar::Build& B,const solar::LabModel& Model,double Plinth,double Offset)
{
    using namespace solarpaint;
    const auto Grid=solar::labGridPort(Model);
    const bool Wall=B.unitAnchor().face==solar::Face::Facade;
    auto At=[&](double X,double Y,double Z){return P(B.unitAt(X,Offset+Y,Z));};
    const std::string_view Key=Model.key;
    if(const int Group=solar::trialac::streamGroup(Model);Group>=0){
        const auto Socket=ACStorePort(Group,B.packs);
        const double Z=Plinth+Socket.Z,Y=Model.width*.5+5.;
        const auto Tip=At(Socket.X,Socket.Y,Z),Exit=At(.4,Socket.Y,Z);
        Beam(Tip,Exit,3.1,Graphite,true);
        const auto Elbow=At(-6.,Y,Z-6.);
        UpgradeLead(Exit,At(-8.,Socket.Y,Z),At(-6.,Y,Z),Elbow,1.08,Graphite);
        Beam(Elbow,At(-6.,Y,2.),1.08,Graphite,true);
        Beam(At(-6.,Y,2.),Wall?At(25.,Y,2.):At(-6.,Y,-1.72),2.06,Iron,true);
        return;
    }
    const double Height=Plinth+Grid.height+
        ((Key=="streamac5000" || Key=="sf2400acplus" || Key=="sbmaxac")?solar::packPitch(B.pack)*B.packs:0.);
    const bool Recessed=solar::standby::trialBase(Key)=="sf2400ac" || Key=="sbmaxac";
    const double SeatX=Key=="sf4000mixpro"?MixBenchX(B):Recessed?StackBenchX:0.;
    const double PortY=Key=="sbmaxac"?solar::maxbank::ac(true).y:Grid.side*(Model.width*.5+1.42);
    const auto Port=Grid.side?At(SeatX+Grid.x,PortY,Height):At(Grid.x+1.12,Key=="streamac5000"?10.1:12.6,Height);
    const auto Axis=At(Grid.side?0.:1.,Grid.side,0.)-At(0.,0.,0.);
    const auto Exit=Port+Axis*3.1;
    Beam(Port,Exit,2.4,Graphite,true);
    const double Track=Grid.side?Grid.side*std::max(24.,Model.width*.5+1.25):10.5,Foot=Wall?5.:2.;
    const auto Down=At(21.75,Track,Height-7.);
    UpgradeLead(Exit,Exit+Axis*4.,At(21.75,Track,Height),Down,1.08,Graphite);
    const auto Base=At(21.75,Track,Foot);
    Beam(Down,Base,1.08,Graphite,true);
    Beam(Base,Wall?At(25.,Track,Foot):At(21.75,Track,-1.72),2.06,Iron,true);
}
