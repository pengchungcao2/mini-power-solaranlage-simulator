// HIT-(5–20)L-G3 manual, section 4.1. Inverter envelope 539 × 696 × 232 mm.
// The rear shoulder steps down below the game's fixed connection rail.
// Coordinates of the gland centres are estimates from the underside drawing.
{
    constexpr double Front=-26.8,Rear=-3.6,Top=72.6,Shoulder=30.25;
    constexpr int Enamel=0xe6e8e7,Skirt=0xc9cdcf,Frame=0x464c50;
    Case(-13.8,Mid,33.,20.4,52.3,52.,2.8,Frame);
    Case(-15.35,Mid,61.7,17.4,51.2,12.4,2.1,Frame);
    Case(-18.24,Mid,69.19,12.,49.7,6.32,1.8,Frame);
    // Two rounded die-cast covers, with a straight service seam.
    Cap(-24.13,Mid,(Shoulder+Top)*.5,4.76,53.9,Top-Shoulder,5.25,Enamel);
    Block(-24.13,Mid,Shoulder+2.71,4.76,53.89,5.42,Enamel);
    Cap(-24.13,Mid,18.55,4.76,53.8,23.08,4.79,Skirt);
    Block(-24.13,Mid,27.39,4.76,53.79,5.4,Skirt);
    Block(-24.16,Mid,30.17,4.54,53.31,.16,Steel);
    Cap(-26.54,Mid,48.76,.32,40.31,36.98,4.2,0xf0f1ee);
    Block(-26.54,Mid,32.36,.32,40.3,4.18,0xf0f1ee);
    Cap(-26.54,Mid,20.02,.32,40.3,19.94,3.8,0xd7dada);
    Block(-26.54,Mid,27.90,.32,40.29,4.18,0xd7dada);
    Mark("HOYMILES",Front,Mid,61.82,1.14,0.,Frame);
    // G3 section 4.2: state above PV/AC, then meter/battery.
    Disk(-26.69,Mid,43.04,.055,11.12,Steel);
    Disk(-26.74,Mid,43.04,.032,10.38,Powered?Light:0xa8afb0);
    Disk(-26.77,Mid,43.04,.03,8.88,Enamel);
    auto Indicator=[&](double Y,double Z,bool On){
        Cap(Front-.03,Mid+Y,43.04+Z,.07,1.03,1.03,.18,Frame);
        Cap(Front-.08,Mid+Y,43.04+Z,.07,.78,.78,.12,On?Light:Steel);
    };
    Indicator(0.,2.61,Powered);
    Indicator(-2.39,.24,Powered);
    Indicator(2.39,.24,Powered);
    Indicator(-1.52,-2.31,Powered);
    Indicator(1.52,-2.31,Powered && ShowPack);
    for(double S:{-1.,1.}){
        Block(-13.64,Mid+S*26.19,42.,6.57,.14,13.63,Silver);
        for(int I=0;I<5;++I)
            Block(-13.64,Mid+S*26.28,46.47-1.11*I,I==4?3.5:5.24,.055,.21,Steel);
        if(!InCarton)Block((Rear+15.2)*.5,Mid+S*20.4,37.,15.2-Rear,2.18,4.3,Zinc);
    }
    // Fig. 4-1, front cover uppermost in the bottom view. DC switch
    // beside the PV entries on the left, ground points opposite.
    Beam(At(-15.,Mid-25.95,26.4),At(-15.,Mid-26.74,26.4),3.7,Seal,true);
    Block(-15.,Mid-26.77,26.4,1.29,.36,3.47,Frame);
    for(double Z:{25.3,27.2})
        Beam(At(-15.,Mid+26.,Z),At(-15.,Mid+26.7,Z),1.04,Alloy,true);
    // Two multi-contact PV glands and the adjacent BAT−, BAT+, COM1,
    // COM2, DTS, GEN, EPS and GRID glands. Only PV feeds the player rail.
    Block(-17.54,Mid,7.44,12.42,38.93,.98,Silver);
    auto Gland=[&](double X,double Y,double Dia,bool Pins){
        Beam(At(X,Mid+Y,7.02),At(X,Mid+Y,5.86),Dia,Frame,true);
        Beam(At(X,Mid+Y,5.86),At(X,Mid+Y,3.32),Dia*.81,Seal,true);
        Beam(At(X,Mid+Y,3.32),At(X,Mid+Y,3.),Dia*.7,Steel,true);
        if(Pins)for(int Hole=0;Hole<6;++Hole){
            const double A=UE_PI*Hole/3.;
            const double U=X+.21*Dia*std::sin(A),V=Mid+Y+.21*Dia*std::cos(A);
            Beam(At(U,V,3.02),At(U,V,2.94),Dia*.14,Carbon,true);
        }
    };
    for(double X:{-20.28,-14.48})Gland(X,-15.8,4.82,true);
    for(double Y:{-9.61,-3.63})Gland(-20.28,Y,4.82,false);
    for(double Y:{-9.61,-6.58})
        Beam(At(-13.78,Mid+Y,7.05),At(-13.78,Mid+Y,6.42),1.64,Frame,true);
    for(double Y:{3.36,10.23})Gland(-20.28,Y,4.82,true);
    Gland(-20.28,16.56,2.97,false);
    for(double Y:{0.,7.14,14.4})Gland(-14.48,Y,4.82,false);
    for(int J=-1;J<=1;++J)BottomFan(-7.95,Mid+J*9.39,7.21,6.56);
    if(!InCarton){
        for(int J=0;J<Channels;++J){
            // Stagger the two cable bundles below the glands, then ascend
            // on the back of the cabinet. No wire exits the top panel.
            const double X=J<2?-20.28:-14.48,Y=Mid-15.8+(J-1.5)*.72;
            const double Low=J<2?1.14:2.26,Riser=5.1+J*2.4;
            const auto Heel=At(Riser,Y,Low+2.),Rise=At(Riser,Socket(J),26.);
            Cord(At(X,Y,3.),At(X,Y,Low),At(X+1.,Y,Low),At(X+3.,Y,Low),.54);
            Beam(At(X+3.,Y,Low),At(Riser-1.9,Y,Low),.54,CableGrey,true);
            Cord(At(Riser-1.9,Y,Low),At(Riser,Y,Low),At(Riser,Y,Low+1.),Heel,.54);
            Cord(Heel,At(Riser,Y,14.),At(Riser,Socket(J),18.),Rise,.54);
            Cord(Rise,At(Riser,Socket(J),55.),At(Riser,Socket(J),60.),At(1.,Socket(J),62.6),.54);
        }
        if(ShowPack){
            // Dedicated battery pair, routed in the gap between the cases.
            for(int J=0;J<2;++J){
                const double X=-20.28,Y=Mid+(J?-3.63:-9.61),Lane=J?-6.5:-9.7;
                const double Low=J?4.65:5.9;
                const auto Bend=At(Lane,Y,Low),RearTurn=At(Lane,10.89,Low);
                Cord(At(X,Y,3.),At(X,Y,1.15),At(Lane,Y,1.15),Bend,.81);
                Beam(Bend,RearTurn,.81,CableGrey,true);
                Cord(RearTurn,At(Lane,10.89,13.),At(Lane,10.89,44.),At(Lane,12.84,46.),.81);
            }
        }
    }
}
