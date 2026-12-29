        // The plan, its preview and the occupied cutaway share a coordinate
        // frame. The old furnished plan keeps its original cuts and finishes.
        {
            namespace Plan=solar::apartment;
            const bool Stairs=solar::twoStoreys(B);
            const double Rear=Custom?Design.rear():Plan::rear;
            const double HalfWidth=Custom?Design.half():Plan::half;
            const double Centre=Custom?Design.centre():Plan::centre;
            const double Depth=Rear-Plan::front,Width=2.*HalfWidth;
            const auto Bay=Custom?Plan::stairs(Design):Plan::stair;
            const int FrameTone=solar::exterior::frame(Design.frame,White);
            const bool RearCut=Editing && std::abs(G.houseEdit.tools.yaw)>90.;
            const bool Stairwell=Custom && Stairs && Upper;
            // Leave an opening through both the slab and the finish. Trim
            // intersected planks instead of putting steps on top of them.
            auto Slab=[&](double X,double Y,double Z,double D,double W,double H,int Tone)
            {
                if(!Stairwell || !Bay.overlaps(X,Y,D*.5,W*.5))
                {
                    Block(X,Y,Z,D,W,H,Tone);
                    return;
                }
                const double L=X-D*.5,R=X+D*.5,A=Y-W*.5,C=Y+W*.5;
                auto Pad=[&](double X0,double X1,double Y0,double Y1)
                {
                    if(X1-X0>.02 && Y1-Y0>.02)
                        Block((X0+X1)*.5,(Y0+Y1)*.5,Z,X1-X0,Y1-Y0,H,Tone);
                };
                Pad(L,Bay.left,A,C);
                Pad(Bay.right,R,A,C);
                const double U=FMath::Max(L,Bay.left),V=FMath::Min(R,Bay.right);
                Pad(U,V,A,Bay.lo);
                Pad(U,V,Bay.hi,C);
            };
            Slab(Centre,0.,-13.,Depth+30.,Width+30.,23.,Flint);
            // A light studio floor under the cutaway. Without it the hidden
            // sky showed as a dark navy void behind the white interface cards.
            // It ends beyond the frame of every room camera, which all look
            // down by more than thirty degrees.
            constexpr int Studio=0xdfe5ea;
            Slab(Centre,0.,-25.6,9000.,9000.,2.,Studio);
            if(Stairwell) Block(Centre,0.,-330.,9000.,9000.,2.,Studio);
            Slab(Centre,0.,-1.,Depth+30.,Width+30.,1.,FloorStyle>=3?Iron:Timber);
            if(Custom || FloorStyle!=0)
            {
#include "SolarFloorFinish.inl"
            }
            // Stagger the floorboard joints, changing finish at the two
            // partitions. The upper study and bedroom swap sides.
            for(int Side:{-1,1})
            {
                const bool Bedroom=(Side<0)==Living;
                const bool Tile=Side<0 && Living;
                const auto Finish=Bedroom?0xc19776:0xa8805e;
                if(!Custom && FloorStyle==0) for(int Zone=0;Zone<2;++Zone)
                {
                    const double Start=Zone?680.:Plan::front, End=Zone?Plan::rear:665.;
                    const bool Stone=!Zone && Tile;
                    const int Rows=Stone?10:25;
                    const double W=Plan::half/Rows;
                    for(int Row=0;Row<Rows;++Row)
                    {
                        const double Y=Side*(Row+.5)*W;
                        for(double X=Start;X<End;)
                        {
                            const double D=FMath::Min(End-X,Stone?62.:X==Start?69.+(Row*31)%120:179.);
                            const int Shade=(int(X)+Row)%5;
                            const int Tone=Stone?(Shade?Sand:0xbab9b1):
                                Zone?(Shade?Finish:0xb88d66):(Shade?Oak:0xa5734c);
                            Block(X+D*.5,Y,-.45,D-.34,W-.34,.9,Tone);
                            X+=D;
                        }
                    }
                }
                // Low front and side sections reveal the furniture from above.
                const double Y=Side*(HalfWidth+7.5);
                Block(Centre,Y,22.,Depth,15.,44.,Shell);
                Block(Centre,Y,44.5,Depth,15.,1.,White);
                Block(Centre,Side*(HalfWidth+(Custom?.53:-.6)),4.,Depth,1.2,8.,White);
                if(Custom)
                {
                    constexpr auto Entry=solar::living[9];
                    const double Start=Side<0?-HalfWidth-15.:Entry.hi;
                    const double End=Side<0?Entry.lo:HalfWidth+15.;
                    const double U=Plan::front-7.5;
                    Block(U,(Start+End)*.5,7.,15.,End-Start,14.,Shell);
                    Block(U,(Start+End)*.5,14.6,15.,End-Start,1.2,White);
                    Block(U,(Side<0?End:Start)+Side*2.5,10.,15.2,5.,20.,FrameTone);
                    continue;
                }
                Block(37.5,Side*307.+22.,7.,15.,Side<0.?570.:482.,14.,Shell);
                if(RearCut) continue;
                // Recessed paired windows on the far wall. No sill protrudes
                // into a movable object's footprint.
                const double V=Side*480.;
                Block(1086.,V,137.,5.,142.,135.,FrameTone);
                Block(1082.8,V,137.,1.5,131.,123.,0x96b7bf);
                Block(1081.,V,137.,2.,4.,124.,FrameTone);
                Block(1081.,V,73.,3.,139.,5.,Oak);
                for(int Slat=0;Slat<6;++Slat) Block(1080.,V,203.-Slat*3.,2.,143.,2.2,Linen);
            }
            if(RearCut)
                Block(Rear+7.5,0.,22.,15.,Width+30.,44.,Shell);
            else if(Custom)
            {
#include "SolarRearWall.inl"
            }
            else Block(Rear+7.5,0.,113.,15.,Width+30.,226.,Shell);
            Block(Rear+7.5,0.,RearCut?45.:227.,15.,Width+30.,2.,White);
            Block(95.,24.,.15,78.,81.,.3,Oat);
            for(int I=0;I<13;++I) Block(95.,-12.+I*6.,.34,72.,1.2,.08,Timber);
            if(Custom)
            {
                const bool MarkSections=Editing && G.houseEdit.page==2;
#include "SolarPartitions.inl"
                if(MarkSections && G.houseEdit.tools.dimensions)
                {
                    auto DoorStroke=[&](double X,double Y,double EndX,double EndY,double Pen,int Tone)
                    {
                        const double DX=EndX-X,DY=EndY-Y;
                        Part(At((X+EndX)*.5,(Y+EndY)*.5,.20),FVector(std::sqrt(DX*DX+DY*DY)+.18,Pen,.20),
                             Tone,FQuat(FVector::UpVector,std::atan2(DY,DX)));
                    };
#include "SolarDoorSweep.inl"
                }
            }
            else
            {
                // Cut the long internal wall down to reveal the rear rooms.
                // Each opening in the geometry is also open in the collision plan.
                for(const auto& Segment:Plan::dividers)
                {
                    const double X=(Segment.left+Segment.right)*.5;
                    const double Y=(Segment.lo+Segment.hi)*.5;
                    const double D=Segment.right-Segment.left,W=Segment.hi-Segment.lo;
                    const double H=W>D?Plan::wallTop:74.;
                    Block(X,Y,H*.5,D,W,H,Shell);
                    Block(X,Y,H+1.,D+1.,W+1.,2.,Oak);
                    Block(X,Y,4.,D+1.,W+1.,8.,White);
                }
                if(Living)
                {
                    // Give the built-in wall units a solid back above the cut.
                    Block(Plan::spine,-184.,167.,15.,302.,90.,Shell);
                    Block(Plan::spine,12.,148.,15.,62.,52.,Shell);
                }
                for(double S:{-1.,1.})
                {
                    Block(Plan::spine,S*(Plan::jamb-2.),67.,17.,5.,134.,Timber);
                    Block(Plan::spine,S*491.,.15,15.,158.,.3,Timber);
                }
                Block(859.,0.,.15,108.,14.,.3,Timber);
            }
            if(Stairs)
            {
                // One stair bay at matching coordinates on both levels.
                // On the landing the descending treads recede into shadow.
                const double Run=(Bay.right-Bay.left)/11.;
                const double Y=(Bay.lo+Bay.hi)*.5;
                if(Stairwell)
                {
                    Block((Bay.left+Bay.right)*.5,Y,-23.5,Bay.right-Bay.left,Bay.hi-Bay.lo,2.,Graphite);
                    for(double S:{-1.,1.})
                        Block((Bay.left+Bay.right)*.5,Y+S*55.25,-11.,Bay.right-Bay.left,7.5,23.,Timber);
                }
                for(int I=0;I<11;++I)
                {
                    const double X=Bay.right-(I+.5)*Run, H=(I+1)*11.;
                    const int Tone=Upper?(I<4?0x5c4637:I<8?Timber:Oak):Oak;
                    const double Top=Stairwell?(I-10)*1.95:Upper?2.:H;
                    const double Bottom=Stairwell?-22.5:0.;
                    Block(X,Y,(Top+Bottom)*.5,Run-.25,105.,Top-Bottom,Tone);
                    Block(X+Run*.5-1.,Y,Top+(Upper?.1:0.),2.,105.,1.,Upper?Oak:Linen);
                }
                for(double S:{-1.,1.})
                {
                    const double V=Y+S*54.;
                    for(int I=0;I<=5;++I)
                    {
                        const double X=Bay.right-4.-I*50., H=Upper?74.:68.+I*22.;
                        Block(X,V,H*.5,4.,4.,H,Graphite);
                    }
                    Beam(At(Bay.right-4.,V,Upper?74.:68.),At(Bay.left+5.,V,Upper?74.:178.),6.,Oak,true);
                }
            }
        }
