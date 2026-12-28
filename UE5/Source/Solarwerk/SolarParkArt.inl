// Included inside FSolarPainter. All foundations and equipment use the same
// colour/mesh instance queue as the four playable reference modules.
void ParkGround()
{
    using namespace solarpaint;
    // Keep the original delivery lane. The village fields and their houses
    // would intersect later plots, so only draw their distant ridgeline.
    Box(16000.,3350.,-17.,390000.,390000.,30.,0x6a854e);
    Model(91,{16000.,3350.,-100.},FQuat::Identity);
    constexpr int Crops[]={Lea,0x788851,Wheat,0x727d47,0x8b925a};
    for(int K=-4;K<=4;++K)
    {
        const double Mid=K*9200.+3000.;
        Box(-23200.,Mid,-8.,42800.,9190.,14.,Crops[(K+5)%5]);
        Box(54700.,Mid,-8.,38000.,9190.,14.,Crops[(K+7)%5]);
        for(double Side:{-1.,1.})
            Box(17600.+K*3950.,3350.+Side*29500.,-8.,3945.,17300.,14.,Crops[(K+6)%5]);
    }
    Box(-1230.,0.,-2.,650.,117000.,5.,0x565960);
    for(double Side:{-1.,1.})
    {
        Box(-1230.+Side*296.,0.,.77,11.,117000.,.6,White);
        for(int I=1;I<=7;++I)
        {
            const double Y=Side*(2110.+I*1330.);
            Box(-1608.,Y,49.,11.,16.,101.,White);
            Box(-1608.,Y,76.,11.8,16.8,20.,Dark);
            Box(-1608.,Y-8.6,76.,6.,1.,11.,Gold);
        }
        // Keep foliage and poles out of all three low-angle viewing corridors.
        for(int I=0;I<3;++I)
            Tree(-2940.-I*117.,Side*(5120.+563.*I),565.+I*109.,I==1,742+I);
    }
    for(int I=-33;I<=33;++I) Box(-1230.,I*1260.,.72,12.,350.,.59,White);
    Box(-106.,0.,-4.1,1598.,1496.,8.1,0xaba9a4);
    for(double S:{-1.,1.}) Box(-124.,S*723.,.18,1464.,11.,.5,White);
    // A distribution kiosk by the road gives the training pad some scale
    // even before the industrial concession starts.
    Box(-252.,-2580.,8.,398.,508.,20.,0x92979a);
    Box(-252.,-2580.,145.,326.,457.,254.,0xbab9b1);
    Box(-252.,-2580.,283.,354.,489.,22.,Slate);
    for(double S:{-1.,1.})
    {
        Box(-416.,-2580.+S*108.,140.,6.,197.,232.,Iron);
        Box(-419.,-2580.+S*108.,137.,4.,183.,216.,Zinc);
        Box(-422.,-2580.+S*34.,136.,4.,5.,22.,Dark);
        for(int J=0;J<10;++J) Box(-422.,-2580.+S*108.,52.+J*4.,3.,146.,2.2,Dark);
    }
}

// The first row faces the inspection camera. Only that row needs individual
// laminates and a cell pattern. Distant racks have the same silhouette and
// spacing but use two instanced surfaces apiece, one per ten-module tier.
void ParkRack(FVector At,const solar::Build& B,const FQuat& Angle,int Detail)
{
    using namespace solarpaint;
    using namespace solar::parkart;
    const auto U=Angle.RotateVector(FVector::ForwardVector);
    const auto N=Angle.RotateVector(FVector::UpVector);
    const double L=B.length(),W=B.height(), Span=(W+2.)*columns-2., Half=L+1.;
    auto Local=[&](double X,double Y,double Z){return At+U*X+FVector(0.,Y,0.)+N*Z;};
    auto Plate=[&](double X,double Y,double Z,double A,double D,double H,int Tone)
    {
        Part(Local(X,Y,Z),{A,D,H},Tone,Angle);
    };
    for(double S:{-1.,1.})
    {
        const double X=S*(L*.5+1.);
        if(Detail<2)
        {
            Plate(X,0.,0.,L,Span,4.2,0x121c25);
            if(Detail) Plate(S*(Half-1.6),0.,2.,3.2,Span,1.9,Iron);
        }
        else for(int I=0;I<columns;++I)
        {
            const double Y=(I-(columns-1)*.5)*(W+2.);
            Plate(X,Y,0.,L,W,3.8,Iron);
            Plate(X,Y,1.92,L-2.8,W-2.8,.72,I%3?0x101a22:0x121c25);
            if(Detail>=3)
            {
                const int CellRows=B.flex()?6:18,CellColumns=B.flex()?10:6;
                for(int J=1;J<CellRows;++J)
                    Plate(X+(L-4.)*(double(J)/CellRows-.5),Y,2.38,J*2==CellRows?1.12:.45,W-4.,.27,0x405766);
                for(int J=1;J<CellColumns;++J)
                    Plate(X,Y+(W-4.)*(double(J)/CellColumns-.5),2.43,L-4.,.44,.28,0x405766);
            }
        }
        const double Side=S*Span*.315;
        Box(At.X,At.Y+Side,At.Z*.5-1.,10.,10.,At.Z,Iron);
        if(Detail)
        {
            Plate(0.,Side,-5.,Half*1.83,6.,7.,Zinc);
            Plate(S*Half*.64,0.,-4.1,5.,Span,5.,Iron);
            for(double T:{-1.,1.})
                Beam({At.X,At.Y+Side,32.},Local(T*Half*.71,Side,-8.),5.5,Zinc);
            Box(At.X,At.Y+Side,5.,26.,26.,12.,0x92979a);
        }
    }
    if(Detail)
    {
        Plate(0.,0.,-1.,4.6,Span,6.8,Iron);
        if(Detail==1) for(int I=1;I<columns;++I)
            Plate(0.,(I-columns*.5)*(W+2.),2.2,2.*Half,2.2,1.1,Iron);
        if(Detail>=2)
        {
            // Tray below the modules and a downcomer returning into the pad.
            Plate(0.,0.,-13.5,15.,Span,9.,Dark);
            const double Y=At.Y-Span*.315;
            Box(At.X+8.,Y,(At.Z-14.)*.5,7.,8.,At.Z-14.,Dark);
        }
    }
}

// Huawei SUN2000-330KTL-H1. Cabinet dimensions below are in width ×
// height × depth order: 104.8 × 73.2 × 39.5 cm, excluding the steel stand.
// https://solar.huawei.com/de/products/sun2000-330ktl-h1/specs/
void ParkInverter(solar::V Origin,bool Near)
{
    using namespace solarpaint;
    const double X=Origin.x,Y=Origin.y,Z=134.;
    Box(X,Y,7.,134.,190.,18.,0x92979a);
    for(double S:{-1.,1.})
    {
        Box(X+24.,Y+S*41.,99.,9.,8.,166.,Iron);
        Box(X+24.,Y+S*41.,18.,33.,21.,4.,Zinc);
    }
    Box(X+1.,Y,Z,37.5,102.,70.8,0xc4c8ca);
    if(!Near)
    {
        Box(X-18.,Y,Z,3.5,104.8,73.2,White);
        Box(X-20.,Y,Z,1.,17.,8.,Graphite);
        Box(X,Y,55.,12.,31.,83.,Dark);
        return;
    }
    Box(X-17.7,Y,Z,4.,98.4,73.2,White);
    Box(X-17.5,Y,Z,4.,104.8,66.8,White);
    for(double S:{-1.,1.})
    {
        for(double T:{-1.,1.})
        {
            const FVector Pin(X-17.,Y+S*49.2,Z+T*33.4);
            Beam(Pin-FVector(2.75,0.,0.),Pin+FVector(3.1,0.,0.),6.4,White,true);
            Box(X+7.,Y+S*51.,Z+T*25.,22.,2.,11.,0xafb4b8);
        }
        for(int I=-2;I<=2;++I)
            Beam({X-20.2,Y+I*20.,Z+S*34.7},{X-19.,Y+I*20.,Z+S*34.7},2.1,Alloy,true);
        const FVector End(X-19.8,Y+S*4.6,Z);
        Beam(End-FVector(.63,0.,0.),End+FVector(1.,0.,0.),8.,Graphite,true);
    }
    Box(X-19.9,Y,Z,1.,9.2,8.,Graphite);
    for(int I=-1;I<=1;++I) Box(X-20.52,Y+I*2.7,Z+1.6,.38,.98,.85,Mint);
    for(int I=-2;I<=2;++I)
    {
        const double A=Y+I*14.;
        Box(X-4.,A,97.,14.,8.,5.,Dark);
        Beam({X-4.,A,97.},{X-4.,A,81.},3.8,Rubber,true);
        Beam({X-4.,A,81.},{X+9.,A,67.},3.8,Rubber,true);
    }
    Box(X+10.,Y,42.,14.,71.,56.,Iron);
    Box(X+2.,Y,43.,2.,65.,50.,Zinc);
}

// LUNA2000-215-2S10, 115 × 180 × 210 cm, with the offset intake,
// segmented controls and the thin horizontal operating light.
// https://solar.huawei.com/admin/asset/v1/pro/view/0fd2247dd2bd4f2ba5e4926fbdd0e4eb.pdf
void ParkCabinet(solar::V Origin,bool Near)
{
    using namespace solarpaint;
    const double X=Origin.x,Y=Origin.y,Z=16.;
    Box(X,Y,7.,237.,162.,18.,0x92979a);
    // Huawei figures 2-2/3. Fork pockets open on the sides only.
    Box(X,Y,Z+12.1,180.,115.,7.8,0xc4c8ca);
    for(double S:{-1.,1.})Box(X+S*71.9,Y,Z+4.1,36.2,115.,8.2,0xc4c8ca);
    Box(X,Y,Z+4.1,19.8,115.,8.2,0xc4c8ca);
    Box(X+1.,Y,Z+112.6,178.,115.,193.2,White);
    Box(X-88.,Y,Z+112.,3.2,113.,191.,White);
    Box(X-89.7,Y+3.5,Z+112.5,.84,64.,49.1,Dark);
    Box(X-89.7,Y+3.5,Z+58.9,.84,64.,55.8,Dark);
    Box(X-89.7,Y-41.6,Z+64.4,.84,12.4,67.2,Dark);
    Box(X-89.7,Y-41.6,Z+133.1,.84,12.4,9.1,Dark);
    Box(X-89.8,Y,Z+196.3,1.,63.6,4.7,Graphite);
    Box(X-90.,Y+47.,Z+111.9,1.8,4.2,18.3,Graphite);
    if(!Near) return;
    Box(X-90.7,Y-41.6,Z+112.5,.75,8.4,19.2,Graphite);
    Box(X-91.24,Y-41.6,Z+110.6,.52,3.4,3.4,Brick);
    Box(X-91.24,Y-41.6,Z+118.5,.52,1.8,1.8,Zinc);
    Box(X-91.5,Y+47.,Z+111.9,2.4,2.3,14.6,Iron);
    // Ten rectangular SOC segments flanked by alarm and status lamps.
    for(int I=0;I<10;++I) Box(X-90.4,Y+(I-4.5)*2.9,Z+196.3,.54,2.4,.9,Mint);
    Box(X-90.4,Y-29.6,Z+196.3,.54,1.6,1.6,Iron);
    Box(X-90.4,Y+29.6,Z+196.3,.54,1.6,1.6,Mint);
    for(int I=1;I<16;++I) Box(X-90.18,Y-28.5+I*4.,Z+84.,.35,.8,105.6,Zinc);
    for(int J=1;J<13;++J) Box(X-90.1,Y+3.5,Z+31.+J*4.3,.4,64.,.87,Iron);
    for(int J=1;J<6;++J) Box(X-90.1,Y+3.5,Z+88.+J*8.15,.4,64.,.73,Iron);
    for(int J=1;J<13;++J) Box(X-90.1,Y-41.6,Z+30.8+J*5.17,.4,12.4,.72,Iron);
    for(double S:{-1.,1.})
        Box(X-80.,Y+S*57.38,Z+112.,1.4,.59,192.,Zinc);
    Box(X,Y,Z+209.5,135.5,81.2,.8,0xc4c8ca);
    Box(X,Y,Z+209.9,133.5,79.,.2,White);
}

// LUNA2000-2.0MWH-2H1. Use the 20-foot, six-leaf enclosure shown in
// Huawei's 2.0 MWh sheet (605.8 × 243.8 × 289.6 cm). The external PCS
// rack is a schematic representation of its three conversion stages.
// https://solar.huawei.com/download?p=/-/media/Solar/datasheet/LUNA200020MWH2H14H1.pdf
void ParkContainer(solar::V Origin,bool Near)
{
    using namespace solarpaint;
    const double X=Origin.x,Y=Origin.y,Z=22.;
    Box(X,Y,10.,304.,654.,24.,0x92979a);
    Box(X+1.,Y,Z+144.8,232.,598.,273.,White);
    for(double S:{-1.,1.})
    {
        Box(X,Y,Z+144.8+S*138.,243.8,605.8,13.6,0xc4c8ca);
        for(double T:{-1.,1.})
            Box(X+S*114.,Y+T*295.,Z+144.8,15.8,15.8,271.,White);
    }
    Box(X-116.,Y+53.,Z+145.,3.,469.,246.,Dark);
    for(int I=0;I<6;++I)
    {
        const double D=Y+53.+(I-2.5)*78.;
        Box(X-118.,D,Z+145.,5.,75.,239.,White);
        Box(X-121.,D+(I%2?-21.:21.),Z+93.,3.,24.,4.,Iron);
        if(!Near) continue;
        Box(X-120.6,D,Z+98.,1.3,74.,2.,0xc4c8ca);
        for(double H:{64.,143.,224.})
            Box(X-121.,D+(I%2?34.:-34.),Z+H,4.,7.,8.,Zinc);
        Box(X-121.,D+(I%2?-29.:29.),Z+145.,2.8,2.4,236.,Zinc);
        if(I==4) Box(X-121.,D,Z+174.,2.,42.,113.,0xc4c8ca);
    }
    Box(X-117.,Y-235.,Z+208.,7.,92.,121.,Iron);
    Box(X,Y-298.,Z+208.,220.,6.,123.,Iron);
    if(Near)
    {
        for(int I=0;I<19;++I)
        {
            Box(X-121.,Y-235.,Z+152.+I*6.2,3.,93.,3.8,0xc4c8ca);
            Box(X,Y-301.8,Z+152.+I*6.2,220.,3.,3.8,0xc4c8ca);
        }
        for(int I=0;I<6;++I) Box(X-119.,Y-235.,Z+34.+I*18.,9.,92.,3.,0xc4c8ca);
        for(double S:{-1.,1.})
        {
            Box(X+S*54.,Y-300.,Z+78.,104.,3.,112.,0xc4c8ca);
            Box(X+S*54.,Y-302.,Z+78.,100.,2.,107.,White);
            Box(X+S*14.,Y-304.,Z+72.,17.,3.,5.,Zinc);
        }
        for(int I=-8;I<=8;++I) Box(X,Y+I*33.,Z+290.1,219.,4.,1.8,White);
    }
    const double PX=X+6.,PY=Y+525.;
    Box(PX,PY,7.,172.,389.,18.,0x92979a);
    Box(PX,PY,56.,77.,362.,80.,Zinc);
    Box(PX+24.,PY,145.,11.,361.,111.,Iron);
    for(int I=-1;I<=1;++I)
    {
        const double Side=PY+I*118.;
        Box(PX,Side,138.,46.,108.,84.,0xc4c8ca);
        Box(PX-23.,Side,138.,3.,104.,78.,White);
        Box(PX-25.,Side,138.,2.,18.,7.,Graphite);
        Box(PX-39.,Side,56.,3.,110.,69.,Dark);
        if(Near) for(int J=0;J<8;++J) Box(PX-41.,Side,32.+J*7.,3.,104.,2.2,Iron);
    }
}

void ParkArrays(const solar::Game& G)
{
    using namespace solarpaint;
    using namespace solar::parkart;
    const auto Layout=plan(G);
    const auto& B=G.cfg;
    const auto Angle=Tilt(B.tilt());
    const double TableStep=(B.height()+2.)*columns+28.;
    // A continuous apron expands in depth and width only when needed.
    const int Lanes=std::min(4,std::max(Layout.cabinets,Layout.containers));
    const double PadWidth=750.+480.*(std::max(1,Lanes)-1);
    const double PadEnd=Layout.containers?container(Layout.containers-1).y+802.:1350.;
    const double PadStart=807.;
    Box(-904.+PadWidth*.5,(PadEnd+PadStart)*.5,-4.,PadWidth,PadEnd-PadStart,9.,0xa59f93);
    if(Layout.cabinets>4)
    {
        const double Edge=cabinet(Layout.cabinets-1).y-154.;
        Box(171.,(Edge-824.)*.5,-4.,2150.,-824.-Edge,9.,0xa59f93);
    }
    for(int I=0;I<Layout.cabinets;++I) ParkCabinet(cabinet(I),I==0);
    for(int I=0;I<Layout.containers;++I) ParkContainer(container(I),I==0);
    for(int I=0;I<Layout.groups;++I)
    {
        const auto Base=field(I);
        // Place each drive on the plot's leading and lower edge so adjacent
        // plots share the same service lane without coplanar surfaces.
        Box(Base.x-540.,Base.y,-4.,196.,plotY,10.,0xa59f93);
        Box(Base.x-540.+plotX*.5,Base.y-plotY*.5,-3.,plotX,226.,10.,0xa59f93);
        for(int R=0;R<rows;++R)
        {
            const double X=Base.x+R*rowStep;
            Box(X,Base.y,-6.,524.,plotY-452.,11.,(R+I)%2?Lea:0x788851);
            for(int T=0;T<tables;++T)
            {
                const double Y=Base.y+(T-tables/2)*TableStep;
                // Detail is independent of total ownership. The close-up
                // camera always targets the centre table of the first row.
                const int Detail=I?0:R?1:T==tables/2?3:2;
                ParkRack({X,Y,Layout.array.z},B,Angle,Detail);
            }
        }
        ParkInverter(inverter(I),I==0);
    }
}
