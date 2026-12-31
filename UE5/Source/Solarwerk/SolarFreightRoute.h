#pragma once

#include "SolarLayout.h"

// Render-only plan. Use the commissioned plot until handover, regardless of
// the incoming equipment, progress, camera or newly proposed panel positions.
namespace solartruck
{
inline constexpr double TesterOffset=201.;
struct Landing
{
    double X=-423.,Y=-172.,TruckX=-1230.;
    bool pickup=false,offsite=false;
};

// Cab dimensions in cm. Wiper offsets follow the glass normal, so the
// rubber lip keeps the same clearance over the whole parked blade.
struct CabTrim
{
    static constexpr double Rake=.165,GlassY=705.,GlassZ=237.,GlassThickness=3.;
    static constexpr double BladeDiameter=2.2,BladeDepth=(GlassThickness+BladeDiameter)*.5+.2;
    static constexpr double LampX=87.,LampWidth=30.,SignalX=105.,SignalWidth=5.;
    static constexpr double RailX=121.,RailWidth=10.,MarkerWidth=2.4;
    static constexpr double MarkerX=RailX+(RailWidth+MarkerWidth)*.5-.3;
};

// Local centimetres, positive along the pull direction. The fork top
// carries the slats until the runners land. Only then can it disengage.
struct PalletJack
{
    static constexpr double TravelLift=8.,ForkDrop=.9,ForkWidth=15.,Cap=.96;
    static constexpr double Heel=14.,BridgeFront=9.,BridgeHalfGap=19.,BridgeBottom=20.;
    static constexpr double LoadRadius=3.6,SteerRadius=8.6;
    static constexpr double RunnerWidth=13.,FootWidth=11.6,RunnerTop=2.2,BoardTop=12.;
    double Lane,Underside,Yoke,Tail,Lift,BladeTop;
    PalletJack(double Length,bool Upgrade,bool Panel,double Retreat,double T)
    {
        auto Ease=[](double U){ U=std::clamp(U,0.,1.); return U*U*(3.-2.*U); };
        Lane=Upgrade && !Panel?27.:48.;
        Underside=Upgrade?(Panel?9.6:9.8):9.4;
        Yoke=Length*.5+Heel+Retreat*(Length-4.);
        Tail=Yoke-Length+6.;
        Lift=TravelLift*(1.-Ease((T-.936)/.011));
        BladeTop=Underside-ForkDrop*Ease((T-.947)/.003);
    }

    static double RibFall(double Depth,double Drop)
    {
        return 5.5*Drop*std::clamp((Depth-64.)/48.,0.,1.);
    }
    // The seven outer 7 cm ribs are steps, not a continuous plane.
    // Roll over each leading edge until the next tread takes the load.
    static double WheelBase(double Depth,double Radius,double Drop)
    {
        if(Depth<=63. || !Drop) return 0.;
        double Height=-5.9*Drop;
        if(Depth>113.5+Radius) return Height;
        auto OverEdge=[&](double End,double Top)
        {
            const double Gap=std::max(0.,Depth-End);
            if(Gap<Radius) Height=std::max(Height,Top+std::sqrt(Radius*Radius-Gap*Gap)-Radius);
        };
        OverEdge(63.,0.);
        for(int I=10;I<=16;++I) OverEdge(I*7.,-RibFall(I*7.-3.5,Drop));
        OverEdge(113.5,-5.5*Drop);
        return Height;
    }
    // Keep the smooth gait trajectory, lifting only the sole where a real
    // rib protrudes. A 2 cm contact radius eases the step off each edge.
    static double SoleBase(double Depth,double Drop)
    {
        const double Grade=-RibFall(Depth,Drop)-.4*Drop*std::clamp((Depth-112.)/6.,0.,1.);
        return std::max(Grade,WheelBase(Depth,2.,Drop));
    }
};

inline Landing UpgradeLanding(const solar::Build& B,bool Panels,bool Van=false)
{
    // One bounded list for the entire sweep. Neither small props nor the
    // newly ordered hardware can displace the camera between stages.
    struct Obstacle { double Left,Right,Low,High; };
    Obstacle Blocks[solar::capacity+solar::energy::maxPanels+3];
    int N=0;
    auto Block=[&](double X,double Y,double DX,double DY)
    {
        if(X-DX>24. || X+DX<-1580. || std::abs(Y)>4120.+DY) return;
        Blocks[N++]={X-DX,X+DX,Y-DY,Y+DY};
    };
    for(int I=0;I<B.items;++I)
    {
        const auto& D=B.decor[I];
        if(D.rooftop()) continue;
        // Allow for the pitched eaves and for the rotating crown meshes.
        if(D.tree()) Block(D.at.u,D.at.v,1.44*D.radius(),1.44*D.radius());
        // The front canopy projects 28 cm beyond the roof edge of an
        // unscaled house. Keep that allowance when the template grows.
        else Block(D.at.u,D.at.v,D.depth()+.30*D.scalePct+4.,D.width()+.17*D.scalePct+4.);
    }
    for(int I=0;I<B.count;++I)
    {
        const auto Site=B.panelSite(I);
        if(Site!=solar::Site::Garden && Site!=solar::Site::Wall) continue;
        const auto C=B.center(I);
        if(Site==solar::Site::Wall && C.z-.5*B.panelHeight(I)>220.) continue;
        Block(C.x,C.y,B.extent(I,{1.,0.,0.})+16.,B.extent(I,{0.,1.,0.})+16.);
    }
    const auto Anchor=B.unitAnchor();
    const bool Forecourt=Anchor.face==solar::Face::Ground && Anchor.u<0.;
    const bool LowWall=Anchor.face==solar::Face::Facade && Anchor.u<260.;
    if((Anchor.face==solar::Face::Ground && Anchor.u<65.) || LowWall)
        for(int I=0;I<(B.luna()?2:B.stationCount());++I)
            Block(LowWall?B.unitPos().x:Anchor.u,Anchor.v+B.stationOffset(I),40.,54.);
    auto Free=[&](double X0,double X1,double Y0,double Y1)
    {
        for(int I=0;I<N;++I)
        {
            const auto& D=Blocks[I];
            if(X0<D.Right && X1>D.Left && Y0<D.High && Y1>D.Low) return false;
        }
        return true;
    };
    // These sites leave only one passage through the vegetable beds.
    // Keep service racks, return crates and the mobile mast to their west.
    const bool Beds=!B.emptyLot && (B.wall() || B.site==solar::Site::Garden);
    const double DefaultX=Beds?(Panels?-640.:-690.):Forecourt?-621.:-423.;
    // Dimensions include the outside mirrors. The van extends 109.5 cm
    // either side and the lorry 143 cm. Their front bumpers finish 338.5
    // and 1270.5 cm beyond the load centre. Allow a further 10 cm.
    const double Half=Van?120.:153.;
    const double Start=Van?-1585.:-1483.;
    const double Nose=Van?349.:1281.;
    auto TryLane=[&](double TruckX,Landing& Choice)
    {
        if(!Free(TruckX-Half,TruckX+Half,Start,Nose-512.)) return false;
        for(int J=0;J<=(Beds || Forecourt?0:1);++J)
        {
            const double X=J?-621.:DefaultX;
            // Keep the courier's last backward swing clear of the parked
            // van. Their outside sleeve reaches up to 365 cm behind X.
            if(Van && X-TruckX<483.) continue;
            for(int I=0;I<=(Beds?2:10);++I)
            {
                const double Y=Landing{}.Y+((I+1)/2)*(I%2?68.:-68.);
                if(!Free(TruckX-Half,TruckX+Half,Nose-512.,Y+Nose)) continue;
                if(Van)
                {
                    // Door opening, half-turn with the parcel, then the
                    // diagonal exit on the opposite side of the drop.
                    if(!Free(TruckX+89.,TruckX+343.,Y-87.,Y+136.) ||
                       !Free(TruckX+175.,X+44.,Y-60.,Y+62.) ||
                       !Free(X-375.,X-80.,Y-61.,Y+174.)) continue;
                }
                else if(!Free(TruckX-153.,TruckX+385.,Y-167.,Y+528.)) continue;
                // Include extended forks, jack handle and operator when
                // backing out. The unpacked covers and test trolley reach
                // different parts of the site from the pallet itself.
                if(Panels)
                {
                    if(!Free(TruckX,X+218.,Y-112.,Y+112.) ||
                       !Free(X+218.,X+334.,Y-65.,Y+65.) ||
                       !Free(X+334.,X+427.,Y-49.,Y+49.) ||
                       !Free(X-94.,X+72.,Y+TesterOffset-58.,Y+TesterOffset+58.)) continue;
                }
                else
                {
                    if(!Van && (!Free(TruckX,X+208.,Y-76.,Y+76.) ||
                                !Free(X+208.,X+293.,Y-49.,Y+49.))) continue;
                    if(!Free(X-118.,X+188.,Y-115.,Y+385.)) continue;
                }
                Choice={X,Y,TruckX};
                return true;
            }
        }
        return false;
    };
    Landing Choice;
    for(double TruckX:{-1230.,-1314.,-1146.})
        if(TryLane(TruckX,Choice)) return Choice;
    // A narrow passage may fall between the three ordinary wheel tracks.
    // Probe each edge once, keeping the whole vehicle on the asphalt.
    for(int I=0;I<N;++I)
        for(double X:{Blocks[I].Left-Half,Blocks[I].Right+Half})
            if(X>=-1340. && X<=-1138. && TryLane(X,Choice)) return Choice;

    // Never use a least-bad intersection. Collect on a flat unobstructed
    // section of the public street. Keep clear of the pavement and leave
    // space for the whole order, the pickup camera and the service rack.
    for(int I=0;I<=22;++I)
    {
        const double Y=((I+1)/2)*(I%2?320.:-320.);
        if(Free(-1540.,-920.,Y-455.,Y+555.)) return {-1230.,Y,-1230.,true};
    }
    // A user can cover even the entire public road with shading volumes.
    // A separate inspection set beyond the terrain avoids a false arrival.
    return {-1230.,-245000.,-1230.,true,true};
}

inline Landing UpgradeLanding(const solar::Build& B,const solar::UpgradeOffer& Offer)
{
    return UpgradeLanding(B,Offer.addPanel(),!Offer.addPanel() && !Offer.pallet());
}
}
