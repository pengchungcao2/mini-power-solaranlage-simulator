#pragma once
#include "CoreMinimal.h"
#include "SolarOrder.h"
#include "SolarFreightRoute.h"

namespace solartruck
{
// Distance-controlled acceleration with a steady middle section.
inline double Run(double T,double A,double B,double Shoulder)
{
    const double U=FMath::Clamp((T-A)/(B-A),0.,1.);
    const double Edge=2.*Shoulder*(1.-Shoulder);
    if(U<Shoulder) return U*U/Edge;
    if(U>1.-Shoulder) return 1.-(1.-U)*(1.-U)/Edge;
    return (U-.5*Shoulder)/(1.-Shoulder);
}
inline double Phase(double T)
{
    return 7.*Run(T,.319,.496,.18)+24.*Run(T,.640,.940,.085)+4.*Run(T,.950,1.,.18);
}
// The load and its operator travel different distances through the corner.
// Keep the truck, lift and arrival keys unchanged. Compress the first and
// last half-strides at each stop so both boots settle under the hips.
inline double Gait(double Distance)
{
    auto Inverse=[](double U,double N,double Edge)
    {
        const double A=FMath::Min(U,1.-U)*(N-Edge);
        const double S=A<Edge*.5 ? FMath::Sqrt(FMath::Max(0.,2.*Edge*A)) : A+Edge*.5;
        return U<.5 ? S : N-S;
    };
    if(Distance<7.) return Inverse(Distance/7.,7.,.84);
    if(Distance<31.) return 7.+Inverse((Distance-7.)/24.,21.,.73);
    return 28.+Inverse((Distance-31.)*.25,4.,.62);
}
inline double FootKey(double Stride)
{
    if(Stride<7.) return 7.*Run(Stride,0.,7.,.84/7.);
    if(Stride<28.) return 7.+24.*Run(Stride,7.,28.,.73/21.);
    return 31.+4.*Run(Stride,28.,32.,.62/4.);
}
inline double Blend(double A,double B,double V)
{
    const double U=FMath::Clamp((V-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}
// Same local centimetres as Pkg(A,D,Z). These slots drive both the tray
// geometry and the camera, including optional items and very large orders.
inline int Parcel(solar::Supply Kind)
{
    using solar::Supply;
    return Kind==Supply::Panel?1:Kind<Supply::Device?2:Kind<Supply::DC || Kind==Supply::Dock?3:4;
}
struct Tray
{
    double A,D,W,L;
    Tray Grid(int I,int N,int Columns) const
    {
        const int Rows=(N+Columns-1)/Columns;
        const int Span=FMath::Min(Columns,N-(I/Columns)*Columns);
        const double Width=W/Rows,Length=L/Columns;
        return {A+((Rows-1)*.5-I/Columns)*Width,D+((Span-1)*.5-I%Columns)*Length,Width,Length};
    }
};
// One complete MC4-Evo 2 pair on a small backing card. The metal
// contacts sit beside their respective, still-empty moulded housings.
// The contents view shows the entire order. Selecting this line focuses
// one complete pair at the open edge, even on a crowded cable tray.
struct ConnectorTray
{
    static constexpr double Span=12.4, Height=5.1;
    int Columns=1,Rows=1;
    double Scale=0.,StepX=0.,StepY=0.;
    double X(int I,int Pairs) const
    {
        const int N=std::min(Columns,Pairs-(I/Columns)*Columns);
        return (I%Columns-.5*(N-1))*StepX;
    }
    double Y(int I) const {return (.5*(Rows-1)-I/Columns)*StepY;}
};

inline ConnectorTray ConnectorLayout(double W,double L,int Pairs)
{
    ConnectorTray Choice;
    for(int C=1;C<=Pairs;++C){
        const int R=(Pairs+C-1)/C;
        const double X=(L-1.)/C,Y=(W-1.)/R;
        const double Fit=std::min({1.,X/ConnectorTray::Span,Y/ConnectorTray::Height});
        if(Fit<=Choice.Scale) continue;
        Choice={C,R,Fit,std::min(X,18.),std::min(Y,8.5)};
    }
    return Choice;
}

inline double PackLength(const solar::Build& B) { return B.flex()?147.:B.length()>185.?210.:188.; }
// Shared by the delivery mesh and the orbit camera. Only the packaging
// moves on opening. The panels keep their installation dimensions in cm.
struct PanelStack
{
    double ShortSide,LongSide,Gauge,Stride,FirstZ;
    int Count;
    explicit PanelStack(const solar::Build& B)
        : ShortSide(FMath::Min(B.panelWidth(0),B.panelHeight(0))),LongSide(B.length()),
          Gauge(B.flex()?.25:3.),Stride(B.flex()?1.6:4.7),FirstZ(B.flex()?13.3:15.95),Count(B.count) {}
    double LayerZ(int I) const { return FirstZ+I*Stride; }
    double CoverZ() const { return 16.+Count*Stride; }
    double TopZ() const { return LayerZ(Count-1)+Gauge*.5+.85; }
};
inline Tray Carton(const solar::Build& B,int Box)
{
    const double L=PackLength(B);
    if(!Box) return {0.,0.,210.,L+4.};
    if(Box==1) return {-42.,0.,B.flex()?111.:120.,L};
    if(B.solarbankMax()){
        // Lay the 67 cm case and both sets of connector tips face-up
        // without shrinking the equipment to the usual 55 cm drawer.
        constexpr double Middle=79.;
        const double Side=(L-Middle-14.)*.5;
        return {61.,(Box-3)*(Middle*.5+3.5+Side*.5),68.,Box==3?Middle:Side};
    }
    return {61.,(Box-3)*L*.318,68.,L*.291};
}
inline Tray Section(Tray Area,const solar::Order& Bill,int Index)
{
    Area.W-=5.; Area.L-=5.;
    const auto Kind=Bill.rows[Index].kind;
    const int Box=Parcel(Kind);
    int N=0,Slot=0;
    bool Bundle=false;
    for(int K=0;K<Bill.size;++K)
        if(Parcel(Bill.rows[K].kind)==Box)
        {
            ++N;
            if(K<Index) ++Slot;
            if(Bill.rows[K].kind==solar::Supply::Dock) Bundle=true;
        }
    if(Box==3)
    {
        // A matched HMS pair shares a single quantity-two line. A mixed
        // pair has two independent lines, one for each inspection target.
        if(N==1) return Area;
        if(!Bill.hasMeter()) return Area.Grid(Slot,N,1);
        // A multi-head bundle shares a short front row between the compact
        // meter and the interconnect. The loose HMS has its own longer row.
        if(Bundle)
        {
            constexpr double Front=18.;
            if(Kind==solar::Supply::Device)
            {
                Area.A+=Front*.5;
                Area.W-=Front;
            }
            else
            {
                Area.A-=(Area.W-Front)*.5;
                Area.W=Front;
                Area=Area.Grid(Kind==solar::Supply::SmartMeter?0:1,2,2);
            }
            return Area;
        }
        // Package upright in the inspection camera. The front row holds
        // the meter, then the optional loose HMS, then the storage head.
        const bool Meter=Kind==solar::Supply::SmartMeter;
        const bool Inverter=Kind==solar::Supply::Inverter;
        const double MeterW=N==3?12.:15.,InverterW=N==3?17.:0.;
        const double Start=Area.A-.5*Area.W+(Meter?0.:MeterW+(Inverter?0.:InverterW));
        Area.W=Meter?MeterW:Inverter?InverterW:Area.W-MeterW-InverterW;
        Area.A=Start+.5*Area.W;
        return Area;
    }
    if(Box==4) return Area.Grid(Slot,N,N<=3?1:2);
    // A wide, shallow drawer for each rail or hardware family.
    return Area.Grid(Slot,N,N<=5?1:2);
}
inline double DeckHeight(double T) { return 117.-110.6*Blend(.505,.637,T); }
inline double CrossingHeight(const solar::Build& B,double X)
{
    // ParkGround() has a continuous concrete apron up to the asphalt.
    if(B.park()) return .5-.55*Blend(-909.,-901.,X);
    // Street() drops the kerb at the load gate. Both couriers cross the
    // granite gutter at 7 mm and the adjacent paving slabs at 8.4 mm.
    const double Paving=.5+.2*Blend(-941.,-936.,X)+.14*Blend(-909.,-904.,X);
    return FMath::Lerp(Paving,B.roof()?.1:-1.,Blend(-764.,-756.,X));
}
inline double DeviceDepth(int Unit)
{
    if(Unit<2 || (Unit>=17 && Unit<=19) || Unit==solar::bdm600x || Unit==solar::hms400) return 6.;
    if(Unit==solar::solarbankMaxUnit) return solar::maxbank::depth(false)+.3;
    if(solar::Sun500::supports(Unit)) return solar::Sun500::depth;
    if(Unit==solar::Flow2400::id) return solar::Flow2400::depth;
    if(Unit==solar::mapSeries::first)return 13.; // MAP0 alone, without the separate LUNA tower
    return (Unit>=8 && Unit<12) || Unit==20?17.:26.;
}
// Leave space to pull the longest 210 x 204 cm skid clear of the toe
// before turning it. Move the stop and straight leg by the same amount
// so the crossing, delivery point and inspection views stay fixed.
inline constexpr double Runout=64.,StopY=312.+Runout;
inline double TruckY(double T,Landing Gate={})
{
    const double P=1.-FMath::Clamp(T/.22,0.,1.);
    const double Stop=StopY+(Gate.Y-Landing{}.Y);
    return Stop-(Stop+1458.)*P*P;
}
struct Track
{
    FVector Center;
    double Angle;
    double Retreat;
    FVector Forward() const { return {FMath::Sin(Angle),-FMath::Cos(Angle),0.}; }
};
inline Track Route(double Steps,double Rear,Landing Gate={})
{
    // Allow time for the operator to walk a wider circle than the load.
    constexpr double Radius=102., Straight=264.+Runout, Bend=326.;
    const double Across=Gate.X-Gate.TruckX-Radius;
    const double S=(Straight+Bend+Across)*FMath::Clamp((Steps-7.)/24.,0.,1.);
    // Ease into the circular part over the last two strides. This preserves
    // the endpoints and tangent velocity of both the load and the tiller.
    auto Transition=[](double D){
        constexpr double L=68.;
        if(D<=-L)return 0.;
        if(D>=L)return D;
        return (D+L)*(D+L)/(4.*L);
    };
    const double Entry=Transition(S-Straight),Exit=Transition(S-Straight-Bend);
    const double A=.5*PI*FMath::Clamp((Entry-Exit)/Bend,0.,1.);
    const double X=Gate.TruckX+Radius*(1.-FMath::Cos(A))+Exit;
    const double Y=Rear+226.-344.*FMath::Min(1.,Steps/7.)-(S-Entry)-Radius*FMath::Sin(A);
    return {FVector(X,Y,0.),A, FMath::Max(0.,(Steps-31.)*.25)};
}
inline void Frame(double T,double Open,FVector& Eye,FRotator& Look)
{
    const double Rear=TruckY(T);
    const Track Pose=Route(Phase(T),Rear);
    const double Approach=Blend(.127,.339,T), Lower=Blend(.48,.674,T);
    const double Follow=Blend(.333,.505,T), Corner=Blend(.643,.803,T);
    const double Above=Blend(.925,1.,T), Inspect=Blend(0.,1.,Open);
    // Keep the side of the truck in the establishing view. Move up to the
    // operator only after he clears the rear door, then show the full lift.
    const FVector Bay(-803.-47.*Follow,-252.-44.*Follow,264.-74.*Lower);
    Eye=FMath::Lerp(FVector(-333.,1040.,223.),Bay,Approach);
    FVector Aim=FMath::Lerp(FVector(-1230.,Rear+339.,171.),
        Pose.Center+FVector(0.,-180.+112.*Follow,211.-124.*Lower),Approach);
    const double Portrait=Blend(.341,.420,T)*(1.-Blend(.466,.558,T));
    const auto Collar=Pose.Center+FVector(0.,-167.,DeckHeight(T)+147.);
    if(Portrait>0.)
    {
        // Ease the orbit separately from the approach. Linear interpolation
        // of both points would double the pan speed near the face.
        const auto Offset=Eye-Aim;
        // A three-quarter view leaves the jaw, shoulder and direction of
          // travel in the same frame, just above the worker's eye line.
          const FVector SideAngle(126.,-9.,23.);
          const double Sweep=FMath::Atan2(Offset.X*SideAngle.Y-Offset.Y*SideAngle.X,Offset.X*SideAngle.X+Offset.Y*SideAngle.Y);
        const double Bearing=FMath::Atan2(Offset.Y,Offset.X)+Sweep*Portrait;
        const double Radius=FMath::Lerp(Offset.Size2D(),SideAngle.Size2D(),Portrait);
        Aim=FMath::Lerp(Aim,Collar,Portrait);
        Eye=Aim+FVector(FMath::Cos(Bearing)*Radius,FMath::Sin(Bearing)*Radius,
            FMath::Lerp(Offset.Z,SideAngle.Z,Portrait));
    }
    Eye=FMath::Lerp(Eye,Pose.Center+FVector(106.,-494.,189.),Corner);
    Aim=FMath::Lerp(Aim,Pose.Center+Pose.Forward()*69.+FVector(0.,0.,86.),Corner);
    const double Wide=Blend(.621,.713,T)*(1.-Blend(.753,.799,T));
    Eye+=(Eye-Aim)*(.47*Wide);
    Aim.Z-=42.*Wide;
    // A lower, parallel tracking shot shows both wrists against the crossbar
    // and the glance into the yard. Return to the pallet before withdrawal.
    const double Side=Blend(.785,.842,T)*(1.-Blend(.891,.948,T));
    Eye=FMath::Lerp(Eye,Pose.Center+FVector(93.,-167.,119.),Side);
    Aim=FMath::Lerp(Aim,Pose.Center+FVector(156.,0.,128.),Side);
    Eye=FMath::Lerp(Eye,Pose.Center+FVector(183.-29.*Inspect,-295.+45.*Inspect,324.+29.*Inspect),Above);
    Aim=FMath::Lerp(Aim,Pose.Center+FVector(0.,-7.+18.*Inspect,26.),Above);
    Look=(Aim-Eye).Rotation();
}
// A delivery can fit a narrow lane while a wide tracking shot still cuts
// through the neighbouring facade. Shorten only the horizontal camera arm,
// preserving the optical range, focus, and heading. Nearby passes blend
// up to the higher view before the sight line meets the actual wall.
inline void DeliverySight(const solar::Build& B,FVector Aim,FVector& Eye)
{
    if(!B.customEnvironment) return;
    const auto Arm=Eye-Aim;
    constexpr int Steps=32;
    constexpr double BlendRange=132.;
    // Each slab covers half a sample interval either side of the ray.
    const double DX=10.+std::abs(Arm.X)/double(2*Steps);
    const double DY=10.+std::abs(Arm.Y)/double(2*Steps);
    double Along=1.;
    for(int I=0;I<B.items;++I)
    {
        const auto& D=B.decor[I];
        if(D.rooftop()) continue;
        const double X=Aim.X-D.at.u,Y=Aim.Y-D.at.v;
        const double W=DX+(D.tree()?1.44*D.radius():D.depth()+.30*D.scalePct);
        const double L=DY+(D.tree()?1.44*D.radius():D.width()+.17*D.scalePct);
        if(std::abs(X)>W+BlendRange+std::abs(Arm.X) ||
           std::abs(Y)>L+BlendRange+std::abs(Arm.Y)) continue;
        const double H=D.height()+28.+std::abs(Arm.Z)/double(2*Steps);
        for(int J=0;J<Steps;++J)
        {
            const double T=double(J)/Steps;
            if(T>=Along) break;
            const double Gap=std::max({0.,std::abs(X+Arm.X*T)-W,std::abs(Y+Arm.Y*T)-L,Aim.Z+Arm.Z*T-H});
            Along=std::min(Along,T+Gap/BlendRange);
        }
    }
    if(Along>=1.) return;
    const double Plan=Arm.Size2D();
    // A nonzero lateral offset keeps the top-down shot from flipping.
    Along=std::max(.003,Along);
    Eye=Aim+Arm*Along;
    Eye.Z=Aim.Z+std::sqrt(Arm.Z*Arm.Z+Plan*Plan*(1.-Along*Along));
}

// Frame all eight corners in the space between the stage bar and controls.
// The lateral HUD margin is applied by the lens, so orbiting stays centred
// on the contents rather than orbiting an empty point beside the pallet.
inline double InspectionFrame(const solar::Build& B,const solar::Order& Bill,double Open,int Box,int Row,
                              double Aspect,double Turn,double Tilt,double Zoom,FVector& Aim,FRotator& Look)
{
    Tray Area=Carton(B,Box);
    const bool Sensor=Box==3 && Row>=0 && Row<Bill.size &&
        Bill.rows[Row].kind==solar::Supply::SmartMeter && (B.dtsuMeter() || B.solixMeter());
    double PairScale=0.;
    if(Row>=0 && Row<Bill.size && Parcel(Bill.rows[Row].kind)==Box)
    {
        Area=Section(Area,Bill,Row);
        if(Sensor){
            Area.W=FMath::Min(Area.W,12.5);
            Area.L=FMath::Min(Area.L,B.dtsuMeter()?33.:19.);
        }
        else if(Bill.rows[Row].kind==solar::Supply::SmartMeter) Area.L=FMath::Min(Area.L,Area.W*1.52);
        if(Box==3 && !Bill.hasMeter() && Bill.rows[Row].amount==1) Area.W=FMath::Min(26.,Area.W);
        if(Box==4 && Bill.rows[Row].kind==solar::Supply::Connector && Bill.rows[Row].amount>0){
            const auto Cards=ConnectorLayout(Area.W,Area.L,Bill.rows[Row].amount);
            PairScale=Cards.Scale;
            Area.D-=Cards.X(0,Bill.rows[Row].amount);
            Area.A-=Cards.Y(0);
            Area.L=ConnectorTray::Span*PairScale;
            Area.W=ConnectorTray::Height*PairScale;
        }
        else if(Box==4 && Bill.rows[Row].kind!=solar::Supply::YBranch) Area.L=FMath::Min(Area.L,Area.W*1.2);
    }
    const PanelStack Stack(B);
    const double Reveal=Blend(.38,.93,Open);
    const double PanelH=FMath::Lerp(Stack.CoverZ(),Stack.TopZ(),Reveal);
    const bool InDevice=Box==3 && Row>=0 && Row<Bill.size;
    const double Depth=Sensor?(B.dtsuMeter()?6.55:6.67):InDevice && Bill.rows[Row].kind==solar::Supply::Dock?12.:
        InDevice && Bill.rows[Row].kind!=solar::Supply::Device?6.:DeviceDepth(B.unit);
    const double UnitH=FMath::Lerp(B.storage()>0.?66.:40.,18.5+Depth,Blend(2.32,2.95,Open));
    const double SmallH=FMath::Lerp(40.,26.,Blend(Box==2?1.32:3.32,Box==2?1.95:3.95,Open));
    const double H=PairScale>0.?18.435+2.*PairScale:Box==0?FMath::Max(PanelH,FMath::Max(UnitH,SmallH)):Box==1?PanelH:Box==3?UnitH:SmallH;
    // Centre small parts on their foam insert, not the pallet below it.
    const double Floor=Sensor || PairScale>0.?18.435:Box?12.:0.;
    const auto Pad=Route(35.,TruckY(1.)).Center;
    Aim=Pad+FVector(Area.D,Area.A,(H+Floor)*.5+CrossingHeight(B,Pad.X));
    // As the cardboard folds away, lower the lens enough to see the
    // exposed frame edges. Keep the four-carton overview steeper.
    const double PanelAngle=FMath::Lerp(77.,Row>=0?49.:B.count>1?57.:68.,Reveal);
    const double Overview=FMath::Lerp(62.,74.+12.*Blend(32.,98.,PanelH),Reveal);
    const double Angle=Box==1?PanelAngle:PairScale>0.?64.:Box==3?64.:Box?77.:Overview;
    const double Heading=PairScale>0.?105.:Box==1?90.+4.*Reveal:90.;
    Look=FRotator(-FMath::Clamp(Angle+Tilt,Box?44.:52.,86.),Heading+Turn,0.);
    const double TanX=FMath::Tan(32.*UE_PI/180.),TanY=TanX/FMath::Max(.25,Aspect);
    const double MinDistance=PairScale>0.?11.2+4.9*PairScale:Sensor?22.:32.;
    double Distance=MinDistance;
    for(int X:{-1,1}) for(int Y:{-1,1}) for(int Z:{-1,1})
    {
        const FVector Pt=Look.UnrotateVector(FVector(X*Area.L,Y*Area.W,Z*(H-Floor))*.5);
        Distance=FMath::Max(Distance,FMath::Max(FMath::Abs(Pt.Y)/(.59*TanX),FMath::Abs(Pt.Z)/(.59*TanY))-Pt.X);
    }
    return FMath::Max(MinDistance+(H-Floor)*.88,Distance*Zoom);
}
}
