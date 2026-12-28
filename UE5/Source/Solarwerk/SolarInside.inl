    // Floor cutaway in centimetres. Furniture stays on its own storey.
    // The equipment painter owns the battery, which has a fixed footprint.
    // Each floor emits hundreds of these shapes. Submit all box and disc
    // parts through the same transform instead of expanding it per call.
    FORCENOINLINE void RoomPart(const FVector& Base,const FVector& Offset,const FQuat& Turn,
                                double X,double Y,double Z,double D,double W,double H,int Colour,int Shape)
    {
        Part(Base+Offset+Turn.RotateVector(FVector(X,Y,Z)),FVector(D,W,H),Colour,Turn,Shape);
    }
    void Rooms(const solar::Game& G,const solar::Life& Life,solar::Face Floor)
    {
        using namespace solarpaint;
        if(!solar::Build::indoor(Floor)) return;
        static_assert(sizeof(solar::controls)/sizeof(solar::controls[0])==solar::Life::applianceCount);
        const auto& B=G.cfg;
        const auto Base=P(B.surface({Floor,B.house().front,0.}));
        const bool Upper=Floor==solar::Face::OG;
        const bool Living=Floor==solar::livingFloor(B);
        const auto& Design=B.design;
        const bool Custom=Design.custom;
        const bool Editing=G.houseEdit.active;
        const bool FromDesign=Custom && (Editing || !Life.active);
        const int Level=Upper?1:0;
        const int FloorStyle=solar::interior::index(Design.floorStyle[Level]);
        const int WallStyle=solar::interior::index(Design.wallStyle[Level]);
        const int Shell=Custom || WallStyle?solar::interior::wallTones[WallStyle]:0xe6dfd0;
        const int SelectedWall=Editing && G.houseEdit.page==2?G.houseEdit.tools.selected:-1;
        const int Picked=Editing && G.houseEdit.page==3?G.houseEdit.tools.selected:-1;
        const int SelectedItem=Picked>=0 && Picked<int(Design.apps.size()) &&
            Design.apps[Picked].floor==Floor?Picked:-1;
        const bool Down=Life.active && Life.outage() && Life.unmet>1.e-7;
        auto Occupied=[&](int I){ return !Custom && (!Life.active || Life.apps[I].builtIn(B,I)); };
        constexpr int Clay=0xba6446, Linen=0xe6d6be, Oat=0xc4ad91, Oak=0xb58a60,
                      Sage=0x789688, Forest=0x405e56, Berry=0x993c36, Brass=0xc49555,
                      Warm=0xffdb79, Sand=0xb9b4a9, Flint=0x8c9493, Teal=0x26767b,
                      Porcelain=0xf9f6ec, Alert=0xf04a30;
        const int Cloth=Upper?Teal:Forest;
        const int DoorTone=Upper?Sage:White;
        FVector Offset=FVector::ZeroVector;
        FQuat Turn=FQuat::Identity;
        auto At=[&](double X,double Y,double Z){ return Base+Offset+Turn.RotateVector(FVector(X,Y,Z)); };
        auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Colour)
        { RoomPart(Base,Offset,Turn,X,Y,Z,D,W,H,Colour,0); };
        auto Disc=[&](double X,double Y,double Z,double D,double W,double H,int Colour)
        { RoomPart(Base,Offset,Turn,X,Y,Z,D,W,H,Colour,1); };
        auto Front=[&](double X,double Y,double Z,double D,double Radius,int Colour)
        { Beam(At(X-D*.5,Y,Z),At(X+D*.5,Y,Z),Radius*2.,Colour,true); };
        auto Signal=[&](int I)
        {
            if(!Life.active || !Life.on(I)) return Iron;
            return Down?Alert:Life.outage()?Warm:Mint;
        };
        auto Handle=[&](double X,double Y,double Z,double Width)
        {
            for(double S:{-1.,1.}) Block(X-1.6,Y+S*(Width*.5-1.8),Z,3.8,1.2,1.4,Iron);
            Beam(At(X-3.5,Y-Width*.5,Z),At(X-3.5,Y+Width*.5,Z),1.6,Alloy,true);
        };
        auto Pot=[&](double X,double Y,double Z,double D,double H)
        {
            Disc(X,Y,Z+D*.425,D,D,D*.85,Clay);
            Disc(X,Y,Z+D*.83,D*1.1,D*1.1,D*.17,Clay);
            Disc(X,Y,Z+D*.93,D*.92,D*.92,D*.06,0x60432d);
            const auto Root=At(X,Y,Z+D*.93);
            for(int K=0;K<9;++K)
            {
                const double A=K*2.399963+X;
                const FVector Dir(std::cos(A),std::sin(A),0.);
                const auto Stem=Root+Dir*(D*.48)+FVector::UpVector*(H*(.21+.047*K));
                Beam(Root,Stem,D*.047,Forest);
                Branch(Stem,Stem+Dir*(D*.42)+FVector::UpVector*(H*.52),
                       FVector(-Dir.Y,Dir.X,.45),D*1.17,K%3?LeafB:LeafA);
            }
        };

        // Planning, installation and the occupied home share one floor.
#include "SolarApartment.inl"
#include "SolarSuite.inl"

        const auto& Fridge=solar::controls[0];
        const auto& Dishwasher=solar::controls[2];
        const auto& Hob=solar::controls[5];
        const double FY=Fridge.y,DY=Dishwasher.y,HY=Hob.y;
        const auto& Washer=solar::controls[3];
        const double WY=Washer.y,WX=Washer.x;
        const auto& TV=solar::controls[1];
        const double TX=TV.x,TY=TV.y;

        if(!Custom && Living)
        {
            // Fixed kitchen. Removing a machine reveals a spare cabinet door.
            for(int I:{2,5}) if(!Occupied(I))
            {
                Block(599.6,solar::controls[I].y,48.,3.1,59.3,75.,DoorTone);
                Handle(598.,solar::controls[I].y,81.,32.);
            }
            Block(635.,-185.,5.,52.,300.,10.,Dark);
            Block(632.,-185.,48.,62.,300.,76.,DoorTone);
            Block(630.,-185.,88.,68.,301.,4.,Oak);
            for(double Y:{-305.,-185.,-125.})
            {
                const int N=Y==-185.?1:3;
                for(int I=0;I<N;++I)
                {
                    const double Span=76./N;
                    Block(599.6,Y,10.+(I+.5)*Span,3.1,59.3,Span-.65,DoorTone);
                    Handle(598.,Y,10.+(I+1.)*Span-5.,32.);
                }
            }
            Block(664.,-185.,123.,2.5,300.,65.,Sand);
            for(int I=0;I<5;++I)
                for(int J=0;J<12;++J)
                {
                    const double Y=-322.5+25.*J;
                    if(Y>-241. && Y<-122. && I>0) continue;
                    Block(662.,Y,96.5+I*13.,1.8,24.5,12.5,White);
                }
            for(double Y:{-305.,-245.,-65.})
            {
                Block(647.,Y,182.,34.,59.5,58.,DoorTone);
                Handle(630.,Y,159.,31.);
                Block(633.,Y,152.,5.,53.,2.,Life.powered(4) && Life.apps[4].floor==Floor?Warm:Iron);
            }
            Block(641.,HY,148.,43.,59.,8.,Iron);
            for(int K=-4;K<=4;++K) Block(619.,HY+5.*K,148.,1.2,2.,4.,Graphite);
            Block(625.,-185.,90.65,46.,50.,1.3,Alloy);
            Block(625.,-185.,91.4,38.,43.,.6,Iron);
            Block(625.,-185.,91.8,32.,36.,.34,Dark);
            Disc(626.,-184.,92.1,6.,6.,.6,Alloy);
            Beam(At(651.,-185.,90.),At(651.,-185.,122.),3.8,Alloy,true);
            Beam(At(651.,-185.,121.),At(628.,-185.,121.),3.8,Alloy,true);
            Beam(At(629.,-185.,122.),At(629.,-185.,114.),3.8,Alloy,true);
            Block(624.,-127.,90.8,31.,39.,1.6,Timber);
            Disc(630.,-131.,92.6,19.,19.,2.,Porcelain);
            for(int K=-1;K<=1;++K)
                Ellipsoid(At(628.+K*4.,-131.+K*K*4.,96.),FVector(7.,7.,8.),K==0?Gold:Berry);
            Pot(643.,-308.,90.,18.,26.);

            // Laundry alcove with a front-loading washer and a slatted basket.
            Block(354.,-327.,76.,12.,156.,152.,Shell);
            Block(354.,-327.,153.,13.,156.,2.,Oak);
            Block(298.,-252.,45.,116.,10.,90.,Shell);
            Block(298.,-252.,91.,116.,10.,2.,Oak);
            Block(308.,-294.,42.,58.,61.,84.,DoorTone);
            Handle(279.,-294.,72.,36.);
            Block(308.,-324.,86.5,74.,134.,3.,Oak);
            Block(330.,-324.,131.,34.,134.,4.,Oak);
            for(int I=0;I<3;++I)
            {
                Disc(333.,-370.+I*17.,142.,14.,14.,18.,I==1?Teal:White);
                Disc(333.,-370.+I*17.,153.,7.,7.,5.,I==1?Gold:Blue);
                Block(325.8,-370.+I*17.,143.,1.,8.,6.,I==1?White:Blue);
                Block(311.,-295.,91.+I*6.,30.,41.,6.,I==1?Oat:White);
            }
            Disc(131.,-353.,3.,43.,43.,6.,Timber);
            for(int K=0;K<17;++K)
            {
                const double A=K*2.*UE_PI/17.;
                const FVector D(std::cos(A),std::sin(A),0.);
                Beam(At(131.,-353.,3.)+D*20.,At(131.,-353.,51.)+D*24.,6.,Oak);
            }
            for(double Z:{10.,40.,50.}) Disc(131.,-353.,Z,44.+Z*.13,44.+Z*.13,2.,Timber);
            Ellipsoid(At(131.,-353.,51.),FVector(43.,44.,13.),Oat);
            Ellipsoid(At(125.,-355.,55.),FVector(26.,31.,16.),White);

        }
        if(!Custom)
        {
            // Dining nook. The table and chairs share one placement exclusion.
            for(double S:{-1.,1.})
            {
                const double CY=-140.+S*71.;
                for(double A:{-1.,1.}) for(double D:{-1.,1.})
                    Beam(At(192.+A*21.,CY+D*19.,1.),At(192.+A*17.,CY+D*15.,44.),3.8,Timber,true);
                Block(192.,CY,44.,47.,42.,4.,Oak);
                Block(192.,CY,47.5,42.,38.,3.,Cloth);
                for(double A:{-1.,1.})
                    Beam(At(192.+A*19.,CY+S*19.,44.),At(192.+A*19.,CY+S*25.,85.),4.,Timber,true);
                Block(192.,CY+S*25.,78.,45.,4.,16.,Oak);
                for(double D:{-1.,1.})
                    Block(192.+D*49.,-140.+S*30.,36.,6.,6.,72.,Timber);
            }
            Block(192.,-140.,74.,122.,80.,5.,Oak);
            Block(192.,-140.,76.8,38.,79.,.6,Linen);
            for(double S:{-1.,1.})
            {
                const double X=192.+S*31.,Y=-140.+S*17.;
                Disc(X,Y,77.,30.,30.,1.,Cloth);
                Disc(X,Y,78.2,24.,24.,1.7,Porcelain);
                Disc(X,Y,79.2,18.,18.,.53,Linen);
                Disc(X-S*27.,Y,82.,9.,9.,10.,White);
                Disc(X-S*27.,Y,87.2,7.,7.,.7,Timber);
                for(double A:{-1.,1.}) Block(X+A*18.,Y,77.3,1.4,18.,1.2,Alloy);
            }
            Pot(192.,-140.,77.2,14.,19.);

            // Low oak media console with books and a pot plant.
            for(double X:{613.,650.}) for(double S:{-1.,1.}) Block(X,TY+97.*S,7.,5.,6.,14.,Graphite);
            Block(633.,TY,32.,53.,221.,38.,Timber);
            for(int J=-2;J<3;++J)
            {
                Block(605.,TY+J*44.,32.,4.,43.5,34.,J==0?Graphite:Oak);
                if(J) Block(602.5,TY+J*44.,42.,1.8,18.,1.6,Dark);
            }
            Block(633.,TY,52.,57.,224.,4.,Oak);
            for(int J=0;J<6;++J)
                Block(629.,TY-97.+J*4.,64.+J%2,16.,3.7,20.+J%2*2.,J%3==0?Clay:J%3==1?Linen:Cloth);
            Pot(630.,TY+90.,54.,17.,24.);
            Pot(582.,355.,0.,34.,95.);

            if(Living)
            {
            // Compact distribution panel. A service fault does not cut power to
            // working appliances. Only a trip without available backup does so.
            Block(658.,12.,134.,14.,54.,73.,White);
            Block(649.5,12.,143.,4.,44.,34.,Dark);
            const int Health=Down?Alert:Life.outage()?Warm:Life.faulted?Gold:Life.active?Mint:Iron;
            Block(647.,12.,153.,1.6,32.,6.,Health);
            // Up to 24 circuits, kept entirely inside the cabinet.
            for(int K=0;K<Life.installed;++K)
            {
                const double Y=-5.5+(K%8)*5.,Z=145.-(K/8)*7.5;
                Block(647.,Y,Z,3.,4.,6.,Alloy);
                Block(644.,Y,Z+(Down?-1.5:1.5),4.,4.,3.,Signal(K));
            }
            for(int K=0;K<4;++K) Block(650.5,12.,106.+3.*K,2.,31.,1.2,Iron);
            }
            else
            {
                // Upstairs the lounge has a reading wall instead of a second TV.
                for(int K=0;K<3;++K)
                {
                    Block(641.,TY,77.+K*35.,40.,162.,4.,Oak);
                    for(int J=0;J<18;++J)
                    {
                        const double H=18.+(J*5+K*3)%11;
                        Block(639.,TY-75.+J*8.6,79.+K*35.+H*.5,27.,7.8,H,
                              J%4==0?Clay:J%3==0?Forest:J%2?Oat:White);
                    }
                }
            }

            // A stitched rug, a three-seat sofa with scattered cushions, and a
            // low oval table. The rug stays below the storage unit's rubber feet.
            Block(255.,206.,.15,302.,294.,.3,Linen);
            for(double S:{-1.,1.})
            {
                for(int K=0;K<3;++K)
                {
                    Block(255.+S*(137.-K*4.),206.,.323,2.1,278.,.039,K==0?Cloth:Oat);
                    Block(255.,206.+S*(137.-K*4.),.345,278.,2.1,.04,K==0?Cloth:Oat);
                }
                for(int K=0;K<34;++K) Block(255.+S*154.,74.+K*8.,.14,7.,2.7,.28,Oat);
                for(double X:{91.,165.}) Block(X,206.+S*102.,8.,8.,7.,16.,Timber);
                Block(128.,206.+S*109.,39.,99.,17.,50.,Cloth);
                Beam(At(79.,206.+S*109.,64.),At(177.,206.+S*109.,64.),17.,Cloth,true);
            }
            Block(128.,206.,25.,99.,208.,23.,Cloth);
            Block(87.,206.,53.,19.,211.,58.,Cloth);
            Beam(At(87.,100.,82.),At(87.,312.,82.),19.,Cloth,true);
            for(int J=-1;J<=1;++J)
            {
                const double Y=206.+J*67.;
                Block(137.,Y,42.,75.,65.5,15.,Sage);
                Beam(At(174.,Y-32.,42.),At(174.,Y+32.,42.),15.,Sage,true);
                Part(At(103.,Y,66.),FVector(22.,64.5,49.),Sage,Tilt(10.));
                Beam(At(99.,Y-32.,89.),At(99.,Y+32.,89.),18.,Sage,true);
                Block(150.,Y,49.7,43.,64.,.55,Sage);
            }
            for(double S:{-1.,1.})
            {
                const FQuat Angle=FRotator(-24.,S*26.,S*13.).Quaternion();
                Part(At(127.,206.+S*77.,69.),FVector(21.,46.,43.),S>0.?Clay:Linen,Angle,2);
                Part(At(138.,206.+S*73.,68.),FVector(4.,8.,7.),S>0.?Oat:Clay,Angle,2);
            }
            Block(153.,151.,51.,58.,40.,2.,Linen);
            Block(182.4,151.,35.,2.,40.,32.,Linen);
            for(int I=0;I<5;++I)
            {
                Block(153.,137.+7.*I,52.3,58.,2.,.7,Oat);
                Block(183.7,137.+7.*I,35.,.75,2.,30.,Oat);
            }
            for(double S:{-1.,1.}) for(double D:{-1.,1.})
                Beam(At(289.+D*24.,213.+S*46.,.3),At(289.+D*18.,213.+S*38.,36.),4.,Graphite,true);
            Disc(289.,213.,37.,79.,133.,5.,Oak);
            Part(At(286.,238.,41.),FVector(29.,21.,3.),Forest,FRotator(0.,-13.,0.).Quaternion());
            Part(At(286.,238.,43.),FVector(27.,20.,2.),Linen,FRotator(0.,-13.,0.).Quaternion());
            Disc(290.,187.,41.,20.,20.,2.,Porcelain);
            Disc(290.,187.,46.,10.,10.,9.,White);
            Disc(290.,187.,50.65,8.4,8.4,.5,Timber);
            Block(290.,194.,47.,3.,5.,3.,White);
            Block(270.,211.,40.8,16.,5.,2.5,Graphite);
        }

        // Ribbed radiator and thermostat beside the lounge window.
        if(!Custom)
        {
            Offset.Y=solar::apartment::half-405.;
            Block(445.,397.,31.,147.,11.,51.,White);
            for(int J=0;J<29;++J) Block(375.+5.*J,390.,31.,3.,4.,47.,Porcelain);
            Beam(At(518.,395.,50.),At(525.,395.,50.),6.,Iron,true);
            Beam(At(523.,395.,50.),At(523.,385.,50.),7.,White,true);
            Offset=FVector::ZeroVector;
        }

        // A custom AC point belongs to this floor only. The cover and
        // short service lead follow the actual mains position. Long runs
        // stay concealed, as on the original exterior connection.
        if(Design.acFloor==Floor)
        {
            const auto Node=P(B.homeOutlet());
            const bool OnWall=Design.wallOutlet(Design.acX,Design.acY);
            const FVector Normal=!OnWall?FVector(0,0,1):
                Design.acX==solar::apartment::front?FVector(1,0,0):Design.acX==Design.rear()?FVector(-1,0,0):
                FVector(0,Design.acY<0.?1.:-1.,0);
            const auto Rot=Normal.Rotation().Quaternion();
            const bool Linked=G.live() && !G.editing && !Editing;
            const bool Sealed=!Editing && G.acProfessional();
            const double Width=Sealed?18.:13.;
            const bool ShowMeter=Linked && HasServiceMeter(B);
            // In the cutaway the front and sides stop below the outlet.
            // Keep a narrow backing strip up to the actual fixing height.
            if(OnWall && (Design.acX!=Design.rear() || (Editing && std::abs(G.houseEdit.tools.yaw)>90.)))
            {
                const double Start=Design.acX==solar::apartment::front?15.:45.;
                const double End=80.+Width*.5+(ShowMeter?12.5:3.);
                Part(Node-Normal*3.5+FVector(0,0,(Start+End)*.5-80.),FVector(7.,Width+6.,End-Start),Shell,Rot);
            }
            if(ShowMeter){
                // The floor plug bends towards +X. The short stand sits on
                // the opposite edge of the same plate, clear of the lead.
                const auto Flip=FQuat(FVector::UpVector,UE_PI);
                if(OnWall)ServiceMeterPanel(Node+FVector(0.,0.,Width*.5+6.9),Rot*Flip,ServiceMeterId(B),true);
                else{
                    Part(Node+FVector(-5.9,0.,8.5),{2.2,4.2,14.4},Zinc);
                    ServiceMeterPanel(Node+FVector(-7.,0.,19.),Flip,ServiceMeterId(B),true);
                }
            }
            auto Plate=[&](double Depth,double Thickness,double Size,int Hue)
            {
                Part(Node+Normal*Depth,FVector(Thickness,Size,Size),Hue,Rot);
            };
            Plate(OnWall?.75:-1.25,OnWall?3.:3.5,Width+1.6,Graphite);
            Plate(OnWall?2.45:.7,1.,Width,Porcelain);
            const auto Centre=Node+Normal*(OnWall?3.:1.3);
            if(Sealed)
            {
                Part(Centre+Normal,FVector(2.,11.,11.),Iron,Rot);
                Part(Centre+Normal*2.1,FVector(.6,6.,1.4),Linked?Mint:Warm,Rot);
            }
            else
            {
                Beam(Centre,Centre+Normal*.7,8.,Iron,true);
                for(int S:{-1,1})
                {
                    const auto Pin=Centre+Rot.RotateVector(FVector(.7,S*1.6,0.));
                    Beam(Pin,Pin+Normal*.35,1.3,Graphite,true);
                }
                if(Linked)
                {
                    const auto Exit=Centre+Normal*8.;
                    Beam(Centre,Exit,5.6,Graphite,true);
                    Beam(Centre+Normal*2.,Centre+Normal*3.,5.9,Mint,true);
                    const auto Bend=Exit+Rot.RotateVector(FVector(.2,0.,-9.));
                    Beam(Exit,Bend,1.15,Graphite,true);
                    Beam(Bend,Bend-Normal*11.,1.15,Graphite,true);
                }
            }
        }

        // Each live appliance has its own rigid transform. The original input
        // controls and the models use the same positions, even after moving.
        const int Count=FromDesign?int(Design.apps.size()):Life.items();
        for(int I=0;I<Count;++I)
        {
            const auto& Device=FromDesign?Design.apps[I]:Life.apps[I];
            if((Life.active || FromDesign?Device.floor:solar::livingFloor(B))!=Floor) continue;
            const auto& Shape=Device.model();
            Turn=FRotator(0.,Device.turn*90.,0.).Quaternion();
            Offset=FVector(Device.x,Device.y,0.)-Turn.RotateVector(FVector(Shape.x,Shape.y,0.));
            const bool Fixed=Occupied(I);
            const bool Running=Life.powered(I);
            if(Device.kind>=solar::sinkKind && Device.kind<=solar::wcKind)
            {
#include "SolarDecor.inl"
            }
            else switch(Device.kind)
            {
            case 0:
            {
                Block(634.,FY,93.,60.,60.,186.,Iron);
                Block(600.,FY,35.,8.,60.,64.,Alloy);
                Block(600.,FY,127.,8.,60.,117.,Alloy);
                for(double Z:{34.,128.})
                {
                    const double Size=Z<40.?41.:75.;
                    for(double S:{-1.,1.}) Block(594.,FY+24.,Z+S*Size*.47,5.,2.3,2.1,Iron);
                    Beam(At(591.5,FY+24.,Z-Size*.5),At(591.5,FY+24.,Z+Size*.5),2.6,White,true);
                }
                Block(595.,FY,Fridge.z,2.2,22.,14.,Dark);
                for(int K=0;K<4;++K) Block(593.7,FY-7.+K*4.5,Fridge.z,.62,3.,6.,Signal(I));
                Part(At(595.4,FY-12.,156.),FVector(1.,16.,22.),Linen,Turn*FRotator(0.,0.,-12.).Quaternion());
                Front(594.,FY-12.,164.,2.3,2.3,Clay);
                for(int J=0;J<4;++J) Block(594.45,FY-12.,159.-J*3.,.5,10.-J,.9,Iron);
                break;
            }
            case 1:
            {
                if(!Fixed)
                {
                    for(double X:{615.,645.}) for(double S:{-1.,1.}) Block(X,TY+S*65.,3.,6.,6.,6.,Iron);
                    Block(630.,TY,28.,40.,147.,46.,Timber);
                    Block(630.,TY,52.,44.,150.,4.,Oak);
                    for(double S:{-1.,1.})
                    {
                        Block(608.,TY+S*36.,28.,4.,69.,40.,DoorTone);
                        Handle(606.,TY+S*36.,40.,18.);
                    }
                }
                for(double S:{-1.,1.})
                {
                    Beam(At(618.,TY+S*55.,54.),At(TX+3.,TY+S*46.,75.),3.,Graphite);
                    Block(627.,TY+S*55.,55.,27.,5.,2.,Graphite);
                }
                Block(TX+4.,TY,TV.z,7.,148.,84.,Rim);
                Block(TX,TY,TV.z,1.3,144.,79.,Running?0x72aabb:Graphite);
                Block(TX-1.,TY+65.,68.,2.,5.,1.9,Signal(I));
                if(Running)
                {
                    Front(TX-.92,TY+35.,129.,.64,12.,Warm);
                    for(int J=0;J<32;++J)
                    {
                        const double Y=TY-69.75+4.5*J;
                        const double Ridge=17.+9.*std::sin(J*.31)+5.*std::cos(J*.7);
                        const double Near=10.+6.*std::sin(J*.45+2.6);
                        Block(TX-1.6,Y,90.+Ridge*.5,.77,4.55,Ridge,Teal);
                        Block(TX-2.2,Y,90.+Near*.5,.65,4.55,Near,Forest);
                    }
                    Block(TX-2.,TY,79.7,1.,144.,21.,0x405766);
                    for(int K=0;K<4;++K) Block(TX-2.8,TY+35.,73.+K*4.,.78,8.+K*4.,1.4,Warm);
                }
                Block(615.,TY,58.,8.,78.,8.,Graphite);
                break;
            }
            case 2:
            {
                if(!Fixed)
                {
                    Block(632.,DY,43.,62.,59.,86.,Alloy);
                    Block(628.,DY,88.,68.,60.,4.,Porcelain);
                    Block(604.,DY,5.,12.,58.,9.,Dark);
                }
                Block(598.,DY,48.,6.,59.4,75.,Alloy);
                Block(594.5,DY,78.,1.5,58.,12.,Dark);
                Block(593.,DY+13.,78.,2.,18.,6.,Signal(I));
                for(int K=0;K<4;++K) Front(593.,DY-21.+K*5.5,78.,2.,1.45,White);
                Handle(595.,DY,Dishwasher.z,46.);
                Block(590.,DY-6.,50.,1.6,21.,37.,Linen);
                for(int J=0;J<3;++J) Block(589.,DY-6.,34.+J*2.4,.65,20.5,1.1,Teal);
                if(Running) Block(588.,DY,.24,7.,15.,.41,Mint);
                break;
            }
            case 3: case 8:
            {
                const bool Dryer=Device.kind==8;
                Block(WX+37.,WY,42.25,59.,59.8,84.5,Dryer?Alloy:White);
                if(Dryer) for(int K=0;K<5;++K)
                    Block(WX+5.,WY,5.+K*1.9,6.,47.,.9,Iron);
                Block(WX+5.6,WY,73.,4.,58.,16.,Porcelain);
                Block(WX+3.,WY-18.,75.,2.,16.,9.,Alloy);
                Front(WX+2.,WY,74.,5.,5.,Graphite);
                Block(WX+3.,WY+17.,74.,2.,19.,11.,Dark);
                Block(WX+1.6,WY+17.,74.,1.4,13.,5.,Signal(I));
                Front(WX+4.,WY,41.,8.,23.,Iron);
                Front(WX,WY,41.,4.,21.,Graphite);
                Front(WX-2.,WY,41.,2.,17.,Running?Dryer?Clay:Teal:Glass);
                Front(WX-3.5,WY,40.,1.5,12.,Dark);
                if(Dryer && Running)
                {
                    for(int J=-1;J<=1;++J)
                        Front(WX-5.,WY+J*6.,39.+J*2.,1.8,4.4,J==0?Linen:Oat);
                }
                else if(Running)
                {
                    for(int J=0;J<6;++J)
                        Front(WX-5.,WY-10.+J*4.,34.+J%3,1.8,3.8,White);
                    Front(WX-5.,WY+8.,48.,1.8,2.1,White);
                }
                break;
            }
            case 4:
            {
                // Brass reading light. A warm shade, under-cabinet strips and the
                // lamp's switch respond together to the household lighting circuit.
                const auto& Lamp=solar::controls[4];
                const double LX=Lamp.x,LY=Lamp.y;
                Disc(LX,LY,1.9,37.,37.,3.8,Graphite);
                Beam(At(LX,LY,3.),At(LX,LY,Lamp.z),3.7,Brass,true);
                Disc(LX,LY,Lamp.z,48.,48.,29.,Running?Warm:Oat);
                Disc(LX,LY,Lamp.z-14.,49.,49.,1.5,Brass);
                Disc(LX,LY,Lamp.z+14.9,49.,49.,1.6,Brass);
                Disc(LX,LY,Lamp.z+15.9,45.,45.,1.1,Running?Porcelain:Iron);
                Disc(LX,LY,Lamp.z+16.7,15.,15.,1.2,Running?Warm:Dark);
                Disc(LX,LY,Lamp.z+17.6,6.,6.,1.4,Signal(I));
                break;
            }
            case 5:
            {
                if(!Fixed)
                {
                    Block(632.,HY,43.,62.,59.,86.,Graphite);
                    Block(628.,HY,88.,68.,60.,4.,Porcelain);
                    Block(604.,HY,5.,12.,58.,9.,Dark);
                }
                Block(598.,HY,48.,6.,59.,75.,Graphite);
                Block(594.4,HY,42.,1.7,51.,43.,Running?Clay:Glass);
                for(double S:{-1.,1.}) Front(592.,HY+S*19.,78.,6.,4.,Alloy);
                Block(594.,HY,78.,2.3,16.,8.,Signal(I));
                Handle(593.,HY,66.,47.);
                Block(Hob.x,HY,90.8,53.,58.,1.6,Graphite);
                for(double X:{613.,638.}) for(double Y:{HY-13.,HY+13.})
                {
                    const bool Hot=Running && (X==613. || Y>HY);
                    Disc(X,Y,91.85,21.,21.,.55,Hot?Alert:Iron);
                    Disc(X,Y,92.24,18.,18.,.36,Hot?Berry:Graphite);
                }
                Disc(638.,HY-13.,98.,19.,19.,12.,Alloy);
                Disc(638.,HY-13.,104.3,20.,20.,1.5,Iron);
                Disc(638.,HY-13.,106.,5.,5.,3.,Graphite);
                Block(638.,HY-13.,101.,4.,26.,2.4,Dark);
                break;
            }
            case 6: // Writing desk with a compact computer, display and keyboard.
            {
                for(double X:{-25.,25.}) for(double Y:{-53.,53.}) Block(X,Y,35.,5.,5.,70.,Timber);
                Block(0.,0.,72.,69.,120.,4.,Oak);
                Block(13.,-11.,75.5,22.,30.,3.,Graphite);
                Block(20.,-11.,88.,5.,6.,24.,Graphite);
                Block(14.,-11.,103.,5.,75.,44.,Dark);
                Block(11.,-11.,103.,1.,72.,41.,Running?Teal:Graphite);
                if(Running)
                {
                    Block(10.,-26.,103.,1.,32.,32.,Porcelain);
                    Block(10.,9.,103.,1.,29.,32.,Blue);
                    for(int K=0;K<5;++K)
                        Block(9.,-26.,113.-K*4.,1.,25.-(K%2)*7.,1.6,K==0?Teal:Iron);
                    for(int K=0;K<6;++K)
                        Block(9.,-1.+K*4.,92.+K*1.5,1.,2.,5.+K*3.,Mint);
                }
                Block(-15.,-12.,75.,16.,43.,2.,Dark);
                for(int K=0;K<5;++K) Block(-21.+K*3.,-12.,76.,2.,40.,1.,Iron);
                Part(At(-15.,21.,75.5),FVector(10.,6.,3.6),Graphite,Turn,2);
                Block(8.,45.,93.,39.,19.,38.,Graphite);
                Front(-12.,45.,105.,2.,2.,Signal(I));
                for(int K=0;K<8;++K) Block(-12.,45.,78.+K*2.,1.,15.,1.,Iron);
                break;
            }
            case 7: // Pedestal fan with guard, hub and a running indicator.
            {
                Disc(0.,0.,2.,42.,42.,4.,Iron);
                Disc(0.,0.,5.,36.,36.,2.,Porcelain);
                Beam(At(5.,0.,5.),At(5.,0.,115.),4.,Alloy,true);
                Block(5.,0.,78.,8.,9.,24.,Porcelain);
                Block(0.,0.,84.,3.,5.,4.,Signal(I));
                Front(7.,0.,115.,19.,8.,Iron);
                for(int K=0;K<3;++K)
                {
                    const double A=K*2.*UE_PI/3.;
                    Part(At(0.,10.*std::sin(A),115.+10.*std::cos(A)),FVector(4.,13.,20.),
                         Running?Teal:Oat,Turn*FRotator(0.,0.,A*180./UE_PI).Quaternion(),2);
                }
                for(int K=0;K<20;++K)
                {
                    const double A=K*UE_PI/10.,C=(K+1)*UE_PI/10.;
                    const FVector Edge=At(-6.,22.*std::sin(A),115.+22.*std::cos(A));
                    Beam(Edge,At(-6.,22.*std::sin(C),115.+22.*std::cos(C)),1.6,White);
                    Beam(Edge,At(-9.,0.,115.),.68,Alloy);
                }
                Front(-9.,0.,115.,4.,5.,Running?Mint:White);
                break;
            }
            case 9: // Two-seat sofa. Cushions, piping and the back all rotate together.
            {
                for(double S:{-1.,1.}) for(double T:{-1.,1.})
                    Block(S*34.,T*72.,8.,7.,6.,16.,Timber);
                Block(0.,0.,25.,91.,167.,22.,Forest);
                Block(36.,0.,57.,20.,165.,46.,Forest);
                Beam(At(36.,-82.,80.),At(36.,82.,80.),18.,Forest,true);
                for(double S:{-1.,1.})
                {
                    Block(-1.,S*76.,43.,88.,18.,45.,Forest);
                    Beam(At(-45.,S*76.,65.),At(43.,S*76.,65.),17.,Forest,true);
                    Block(-11.,S*33.,42.,68.,65.,15.,Sage);
                    Beam(At(-40.,S*33.-32.,42.),At(-40.,S*33.+32.,42.),15.,Sage,true);
                    Block(17.,S*33.,64.,17.,65.,43.,Sage);
                    Part(At(-6.,S*46.,62.),FVector(22.,38.,32.),S>0.?Clay:Linen,
                         Turn*FRotator(-15.,12.*S,16.*S).Quaternion(),2);
                }
                break;
            }
            case 10: // Oak bookcase with alternating books and linen bins.
            {
                Block(18.,0.,86.,4.,92.,172.,Timber);
                for(double S:{-1.,1.}) Block(0.,45.*S,86.,40.,4.,172.,Oak);
                for(int K=0;K<=5;++K) Block(0.,0.,5.+33.*K,40.,87.,4.,Oak);
                for(int K=0;K<5;++K)
                {
                    const double S=K%2?1.:-1.;
                    for(int J=0;J<6;++J)
                    {
                        const double H=18.+(J*5+K*3)%10;
                        Block(-4.,S*(9.+J*5.),7.+33.*K+H*.5,26.,4.7,H,
                              J%3==0?Teal:J%3==1?Clay:Oat);
                    }
                    Block(0.,-S*21.,17.+33.*K,33.,35.,20.,Linen);
                    Block(-17.,-S*21.,20.+33.*K,1.8,12.,5.,Iron);
                }
                break;
            }
            case 11: // Side table and a cup on a coaster.
            {
                for(double S:{-1.,1.}) for(double T:{-1.,1.})
                    Beam(At(23.*S,31.*T,0.),At(17.*S,24.*T,43.),4.,Timber,true);
                Block(0.,0.,44.,62.,80.,4.,Oak);
                Block(0.,9.,47.5,26.,30.,3.,Forest);
                Block(0.,9.,49.5,24.,28.,1.,Linen);
                Disc(-7.,-21.,46.6,18.,18.,1.2,Graphite);
                Disc(-7.,-21.,52.,11.,11.,10.,White);
                Disc(-7.,-21.,57.1,9.,9.,.8,Timber);
                Block(-7.,-14.,52.,3.,5.,4.,White);
                break;
            }
            case solar::bedKind: DoubleBed(); break;
            case solar::wardrobeKind: Wardrobe(); break;
            case solar::diningKind:
            {
#include "SolarDining.inl"
                break;
            }
            default:
            {
                // Web right/up/towards viewer maps to UE local Y/Z/-X.
                // The device transform above rotates each stand with its load.
#include "SolarApplianceParts.inl"
                static_assert(UE_ARRAY_COUNT(Bounds)==solar::bedKind-solar::extraStart+1);
                const int Index=Device.kind-solar::extraStart;
                for(int K=Bounds[Index];K<Bounds[Index+1];++K)
                {
                    const auto& Piece=Pieces[K];
                    const int Colour=Piece.lit && Running?Piece.lit:Piece.colour;
                    const auto Center=At(-Piece.z,Piece.x,Piece.y);
                    if(Piece.form==3) Beam(Center,At(-Piece.d,Piece.w,Piece.h),Piece.diameter,Colour,true);
                    else Part(Center,FVector(Piece.d,Piece.w,Piece.h),Colour,Turn,Piece.form==4?0:Piece.form);
                }
                break;
            }
            }
            if(I==SelectedItem)
            {
                // Attach the brackets to the same local transform as the load.
                // The heavier edge identifies its front even at a quarter turn.
                const double D=Shape.depth*.5,W=Shape.width*.5;
                const double Cap=Shape.height+5.;
                const double Mark=FMath::Min(17.,FMath::Min(D,W)*.65);
                for(double S:{-1.,1.})
                {
                    Block(Shape.x+D*S,Shape.y,1.8,S<0.?4.5:2.5,W*2.,1.6,OutlineObject);
                    Block(Shape.x,Shape.y+W*S,1.8,D*2.,2.5,1.6,OutlineObject);
                    for(double T:{-1.,1.})
                    {
                        const double X=Shape.x+D*S,Y=Shape.y+W*T;
                        Block(X-S*Mark*.5,Y,Cap,Mark+2.,2.8,2.1,OutlineObject);
                        Block(X,Y-T*Mark*.5,Cap,2.8,Mark,2.1,OutlineObject);
                        Block(X,Y,Cap-4.,2.,2.,8.,OutlineObject);
                    }
                }
            }
        }
    }
