// Inside DeviceBody. All surfaces use At(), including the loose item in the
// foam tray and the elevated head in a service scene. Dimensions are in cm.
if(ShowPack && solar::Sun500::supports(Id))
{
    using SXT=solar::Sun500;
    constexpr int Enamel=0xdde0e1, Trim=0xb3bac0, Lid=0x1b1f26;
    const double Front=-SXT::depth*.5, Rear=SXT::depth*.5, Half=SXT::width*.5;
    const double Top=Base+SXT::height, Split=Base+18.1;
    // Product overview and rear bays: 500 Series manual, pp. 7, 14 and 23.
    Case(Front+15.7,0.,Base+9.04,31.4,SXT::width,18.08,1.18,Enamel);
    Case(Front+15.7,0.,Split+5.23,31.38,SXT::width-.54,10.48,.93,0xd3d7da);
    Block(Front+15.7,0.,Split,31.1,SXT::width-.92,.19,Trim);
    Block(Rear-5.8,0.,Base+15.34,2.4,49.,29.6,Trim);
    for(int K=-16;K<=16;++K)
        Block(Rear-2.45,K*1.29,Base+15.35,4.9,.35,29.3,Trim);
    Case(-.3,0.,Top-1.10,SXT::depth-.64,SXT::width-.4,2.2,.62,Enamel);
    Block(-3.1,0.,Top-.013,25.,44.,.06,0xd1d6d8);
    Cap(Front+.2,0.,Base+SXT::height*.5,.57,SXT::width-.42,SXT::height-.77,1.12,Screen);
    const double DisplayPlane=Front-.146;
    for(int K=0;K<4;++K)
        Block(DisplayPlane-.06,(K-1.5)*3.6,Base+21.64,.16,3.2,.30,Powered?0x43c3fb:0x344453);
    for(int K=0;K<6;++K)
    {
        const double Y=(K-2.5)*2.7;
        Disk(DisplayPlane,Y,Base+19.34,.08,.51,Powered && K!=2?0x59d5ff:0x385265);
        Block(DisplayPlane-.024,Y,Base+17.94,.07,1.34,.14,Steel);
    }
    Mark("SUN",DisplayPlane-.13,-.8,Base+5.2,1.15,0.,Enamel);
    Mark("ENERGY XT",DisplayPlane-.13,0.,Base+3.5,1.19,0.,Enamel);
    Mark(Id==SXT::pro?"500 PRO":"500",DisplayPlane-.12,0.,Base+1.5,.73,0.,Trim);
    for(double Sign:{-1.,1.})
    {
        Block(-3.25,Sign*(Half+.03),Base+24.1,14.4,.15,4.7,0x5d6570);
        Block(-3.25,Sign*(Half+.13),Base+25.15,14.45,.22,1.84,Trim);
        Block(SXT::gridX,Sign*(Half-2.68),Base+15.35,6.42,5.36,29.9,Trim);
        for(double Z:{2.2,28.4})Beam(At(11.45,Sign*Half,Base+Z),At(11.45,Sign*(Half+.15),Base+Z),.52,Steel,true);
    }
    // Stagger the positive contact towards the rear, as in the left elevation.
    for(int J=0;J<4;++J)
    {
        for(int Pole:{-1,1})
        {
            const double X=SXT::gridX+Pole*SXT::poleX;
            const double Z=Base+SXT::row(J)+Pole*SXT::poleZ;
            Beam(At(X,-Half,Z),At(X,SXT::pvSide,Z),1.99,Seal,true);
            Beam(At(X,SXT::pvSide+.22,Z),At(X,SXT::pvSide-.04,Z),1.76,Pole>0?0x953e32:Carbon,true);
            if(!Ready || !UsedInput(J))
                Beam(At(X,SXT::pvSide,Z),At(X,SXT::pvSide-.78,Z),1.52,Carbon,true);
            else Beam(At(X,SXT::pvSide-.036,Z),At(X,SXT::pvSide-.08,Z),1.08,Seal,true);
        }
    }
    Beam(At(16.55,-Half,Base+3.5),At(16.55,-Half-.6,Base+3.5),2.1,Lid,true);
    // Right: power key near the front. Parallel, valve, backup, grid, earth.
    const double X=SXT::gridX,Z=Base+SXT::gridZ;
    Beam(At(Front+4.1,Half,Top-5.4),At(Front+4.1,Half+.32,Top-5.4),2.8,Steel,true);
    Beam(At(Front+4.1,Half+.32,Top-5.4),At(Front+4.1,Half+.46,Top-5.4),1.2,Light,true);
    Beam(At(X,Half,Top-5.4),At(X,Half+.95,Top-5.4),3.1,Carbon,true);
    Beam(At(X,Half,Top-9.4),At(X,Half+.85,Top-9.4),1.3,Seal,true);
    Block(X,Half+.39,Base+15.5,5.4,.84,5.2,Carbon);
    Beam(At(X,Half+.75,Base+15.5),At(X,Half+1.32,Base+15.5),4.4,Seal,true);
    Block(X,Half+1.21,Base+17.6,4.2,.64,.65,Steel);
    Block(X,Half+.65,Z,4.6,1.3,3.2,Carbon);
    Block(X,SXT::gridY-.04,Z,3.4,.12,2.3,Seal);
    for(double K:{-.9,0.,.9})Beam(At(X+K,Half,Z),At(X+K,SXT::gridY,Z),.47,Steel,true);
    Beam(At(X+1.9,Half,Base+3.4),At(X+1.9,Half+.5,Base+3.4),1.,Steel,true);
    return;
}

if(ShowPack && Id==solar::Flow2400::id)
{
    using SF=solar::Flow2400;
    const double Front=-1.-SF::depth*.5,Rear=Front+SF::depth,Half=SF::width*.5;
    const double Top=Base+SF::height, Joint=Base+22.27, Brow=Joint+3.75;
    // Two satin castings, a thin shadow joint and a slotted rear heat sink.
    Case(-2.39,0.,Base+11.06,SF::depth-2.78,SF::width,22.12,.91,0x9ea5ae);
    Block(-2.39,0.,Joint-.13,SF::depth-3.52,SF::width-.48,.41,Graphite);
    Case(-2.39,0.,Joint+3.55,SF::depth-2.78,SF::width,7.1,.68,0xb7bdc5);
    Block(Rear-2.82,0.,Base+14.8,1.1,30.,28.28,Steel);
    for(int K=-11;K<=11;++K)
        Block(Rear-1.25,K*1.31,Base+14.8,2.5,.32,27.98,0x555d66);
    for(double Sign:{-1.,1.})
    {
        Block(-4.75,Sign*(Half-.04),Brow,11.91,.27,2.93,Graphite);
        Block(-4.75,Sign*(Half+.11),Brow+1.24,11.91,.19,.54,Steel);
        for(int K=0;K<4;++K)Block(-2.42,Sign*(Half-1.11-K*.43),Top,18.73,.11,.08,Steel);
    }
    Cap(Front-.055,0.,Brow,.36,9.3,2.93,1.42,Screen);
    for(int K=-2;K<=2;++K)Block(Front-.27,K*.45,Brow,.08,.27,.87,Powered?White:Steel);
    for(double Sign:{-1.,1.})Disk(Front-.24,Sign*2.85,Brow,.09,.38,Light);
    Disk(Front,10.67,Brow,.43,2.08,Steel);
    Disk(Front-.41,10.67,Brow,.09,1.52,Alloy);
    Mark("ZENDURE",Front-.079,-10.11,Brow,1.19,0.,0x444d55);
    Mark("SOLARFLOW 2400 PRO",Front-.08,0.,Base+3.2,.83,0.,White);
    Beam(At(6.6,-11.72,Top-.65),At(6.6,-11.72,Top+1.64),.94,Carbon,true);
    // PV sockets on the right, four independent rows and one capped RJ45.
    Block(SF::pvX,Half-.17,Base+20.42,6.24,.93,14.55,Steel);
    for(int J=0;J<4;++J)
    {
        const double Z=Base+SF::pvZ(J);
        for(int Pole:{-1,1})
        {
            const double X=SF::pvX+Pole*FSolixPort::separation;
            Beam(At(X,Half,Z),At(X,SF::pvSide,Z),1.86,Seal,true);
            Beam(At(X,SF::pvSide+.05,Z),At(X,SF::pvSide-.37,Z),1.93,Pole>0?0x9f4334:Carbon,true);
            if(!Ready || !UsedInput(J))
                Beam(At(X,SF::pvSide,Z),At(X,SF::pvSide+.75,Z),1.61,Carbon,true);
            else Beam(At(X,SF::pvSide,Z),At(X,SF::pvSide+.08,Z),1.03,Seal,true);
        }
    }
    Beam(At(SF::gridX,Half-.2,Base+10.51),At(SF::gridX,Half+1.19,Base+10.51),2.48,Carbon,true);
    Block(SF::gridX,Half+1.21,Base+10.51,1.59,.18,1.34,Steel);
    Block(SF::gridX,Half+1.29,Base+10.54,1.28,.19,.91,Seal);
    for(int J=0;J<3;++J)
    {
        const double Z=Base+(J==0?SF::gridZ:J==1?13.67:7.17);
        const double D=J==0?3.5:J==1?4.7:2.56;
        Beam(At(SF::gridX,-Half+.2,Z),At(SF::gridX,SF::gridY,Z),D,Carbon,true);
        Beam(At(SF::gridX,SF::gridY,Z),At(SF::gridX,SF::gridY-.22,Z),D*.79,Seal,true);
        if(J==1)Block(SF::gridX,SF::gridY,Z+2.17,4.1,.81,.62,Steel);
    }
    return;
}
