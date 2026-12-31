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
            const bool Stairwell=Stairs && Upper;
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
            // A fixed 90 m square was visible at the edges on long plans.
            constexpr int Studio=0xdfe5ea;
            const double StudioSize=Plan::studioSpan(Depth,Width);
            // The backdrop ends at -24.6 cm, below the stair base (-24.5).
            // Leave it continuous: splitting the large plane at the opening
            // produced a hairline across the upper-storey overhead view.
            Block(Centre,0.,-25.6,StudioSize,StudioSize,2.,Studio);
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
                            Slab(X+D*.5,Y,-.45,D-.34,W-.34,.9,Tone);
                            X+=D;
                        }
                    }
                }
                // Low front and side sections reveal the furniture from above.
                const double Y=Side*(HalfWidth+7.5);
                Block(Centre,Y,26.,Depth,15.,36.,Shell);
                Block(Centre,Y,44.5,Depth,15.,1.,White);
                Block(Centre,Y,4.,Depth,15.,8.,White);
                if(Custom)
                {
                    constexpr auto Entry=solar::living[9];
                    constexpr double Post=5.;
                    const double Start=Side<0?-HalfWidth-15.:Entry.hi+Post;
                    const double End=Side<0?Entry.lo-Post:HalfWidth+15.;
                    const double U=Plan::front-7.5;
                    Block(U,(Start+End)*.5,7.,15.,End-Start,14.,Shell);
                    Block(U,(Start+End)*.5,14.6,15.,End-Start,1.2,White);
                    Block(U,(Side<0?Entry.lo:Entry.hi)+Side*Post*.5,7.6,15.,Post,15.2,FrameTone);
                    continue;
                }
                constexpr auto Entry=solar::living[9];
                const double Start=Side<0?-HalfWidth:Entry.hi;
                const double End=Side<0?Entry.lo:HalfWidth;
                Block(37.5,(Start+End)*.5,7.,15.,End-Start,14.,Shell);
            }
            if(RearCut)
                Block(Rear+7.5,0.,22.,15.,Width+30.,44.,Shell);
            else
            {
#include "SolarRearWall.inl"
            }
            Block(Rear+7.5,0.,RearCut?45.:227.,15.,Width+30.,2.,White);
            Block(95.,24.,.15,78.,81.,.3,Oat);
            for(int I=0;I<13;++I) Block(95.,-12.+I*6.,.34,72.,1.2,.08,Timber);
            if(Custom)
            {
                const bool MarkSections=Editing && G.houseEdit.page==2;
#include "SolarPartitions.inl"
            }
            else
            {
                // Cut the long internal wall down to reveal the rear rooms.
                // Each opening in the geometry is also open in the collision plan.
                for(const auto& Segment:Plan::dividers)
                {
                    const double X=(Segment.left+Segment.right)*.5;
                    const double Y=(Segment.lo+Segment.hi)*.5;
                    const double D=Segment.right-Segment.left;
                    const bool MainWall=Segment.lo==-Plan::jamb && Segment.hi==Plan::jamb;
                    // The two jambs occupy the last 5 cm of the wall, including its cap.
                    const double W=Segment.hi-Segment.lo-(MainWall?10.:0.);
                    const double H=MainWall?Plan::wallTop:74.;
                    Block(X,Y,(H+8.)*.5,D,W,H-8.,Shell);
                    Block(X,Y,H+1.,D,W,2.,Oak);
                    Block(X,Y,4.,D,W,8.,White);
                }
                if(Living)
                {
                    // Above the cutaway only the distribution panel needs
                    // backing. Start above the wall cap, clear of the bed.
                    Block(Plan::spine,12.,149.,15.,62.,50.,Shell);
                }
                for(double S:{-1.,1.})
                {
                    Block(Plan::spine,S*(Plan::jamb-2.5),(Plan::wallTop+2.)*.5,15.,5.,Plan::wallTop+2.,Timber);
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
                // Keep both 6 cm strings inside the opening and clear of
                // the 105 cm treads. Centre posts over the same supports.
                constexpr double StringWidth=6.;
                const double RailOffset=(Bay.hi-Bay.lo-StringWidth)*.5;
                if(Stairwell)
                {
                    Block((Bay.left+Bay.right)*.5,Y,-23.5,Bay.right-Bay.left,Bay.hi-Bay.lo,2.,Graphite);
                    for(double S:{-1.,1.})
                        Block((Bay.left+Bay.right)*.5,Y+S*RailOffset,-11.25,Bay.right-Bay.left,StringWidth,22.5,Timber);
                }
                for(int I=0;I<11;++I)
                {
                    const double X=Bay.right-(I+.5)*Run, H=(I+1)*11.;
                    const int Tone=Upper?(I<4?0x5c4637:I<8?Timber:Oak):Oak;
                    const double Top=Stairwell?(I-10)*1.95:H;
                    const double Bottom=Stairwell?-22.5:0.;
                    // Seat the full-width edge strip on the step. Embedding it
                    // left two coplanar side faces per tread in oblique views.
                    Block(X,Y,(Top+Bottom)*.5,Run-.25,105.,Top-Bottom,Tone);
                    Block(X+Run*.5-1.125,Y,Top+.3,2.,105.,.6,Upper?Oak:Linen);
                }
                for(double S:{-1.,1.})
                {
                    const double V=Y+S*RailOffset;
                    for(int I=0;I<=5;++I)
                    {
                        const double X=Bay.right-4.-I*50., H=Upper?74.:68.+I*22.;
                        Block(X,V,H*.5,4.,4.,H,Graphite);
                    }
                    Beam(At(Bay.right-4.,V,Upper?74.:68.),At(Bay.left+5.,V,Upper?74.:178.),6.,Oak,true);
                }
            }
        }
