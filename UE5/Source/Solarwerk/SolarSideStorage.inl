// Inside DeviceBody. All surfaces use At(), including the loose item in the
// foam tray and the elevated head in a service scene. Dimensions are in cm.
if(ShowPack && solar::Sun500::supports(Id))
{
    using SXT=solar::Sun500;
    constexpr int Enamel=0xdde0e1, Trim=0xb3bac0, Lid=0x1b1f26;
    const double Front=-SXT::depth*.5, Rear=SXT::depth*.5, Half=SXT::width*.5;
    const double Top=Base+SXT::height, Split=Base+18.1;
    // The shallow aluminium enclosure sits in front of the deep, exposed
    // black cooling comb. Its upper side cheeks flank the wider dark lid.
    Case(Front+15.7,0.,Base+9.04,31.4,SXT::width,18.08,1.18,Enamel);
    Case(Front+15.7,0.,Split+5.23,31.38,SXT::width-.54,10.48,.93,0xd3d7da);
    Block(Front+15.7,0.,Split,31.1,SXT::width-.92,.19,Trim);
    Block(Rear-5.8,0.,Base+15.34,2.4,49.,29.6,Carbon);
    for(int K=-16;K<=16;++K)
        Block(Rear-2.45,K*1.43,Base+15.95,4.9,.35,27.92,Lid);
    Case(-.3,0.,Top-1.10,SXT::depth-.64,SXT::width-.4,2.2,.62,Lid);
    Block(-3.1,0.,Top-.013,25.,44.,.06,0x292c33);
    // Single glass brow, power key, six status indicators and a segmented SOC gauge.
    Cap(Front+.2,0.,Split+5.23,.57,50.4,10.21,.89,Screen);
    const double DisplayPlane=Front-.146;
    Disk(DisplayPlane,-18.52,Split+5.19,.18,2.36,Trim);
    Disk(DisplayPlane-.17,-18.52,Split+5.19,.12,1.82,Carbon);
    Block(DisplayPlane-.30,-18.52,Split+5.7,.054,.15,.78,Light);
    for(int K=0;K<6;++K)
    {
        const double Y=(K-2.5)*3.94;
        Disk(DisplayPlane,Y,Split+6.46,.08,.51,Powered && K!=2?0x59d5ff:0x385265);
        Block(DisplayPlane-.024,Y,Split+5.47,.07,1.34,.14,Steel);
    }
    for(int K=0;K<5;++K)
        Block(DisplayPlane-.06,(K-2)*3.71,Split+3.98,.16,3.54,.41,Powered?0x43c3fb:0x344453);
    Mark("SUNENERGYXT",Front-.09,-.45,Base+8.8,1.74,0.,0x424953);
    if(Id==SXT::pro){
        Cap(Front-.034,0.,Base+5.88,.17,10.6,2.13,.37,0x293740);
        Mark("500 PRO",Front-.17,0.,Base+5.88,1.22,0.,White);
    }else Mark("500",Front-.09,0.,Base+5.88,1.22,0.,Steel);
    for(double Sign:{-1.,1.})
    {
        Block(-3.6,Sign*(Half+.03),Base+13.25,14.4,.15,3.68,0x5d6570);
        Block(-3.6,Sign*(Half+.13),Base+14.28,14.7,.22,1.84,Trim);
        for(int K=-1;K<=1;++K)
            Block(-3.6,Sign*(Half+.034),Base+7.82+K*.94,15.,.11,.41,Trim);
    }
    // Looking at the left cheek, PV1 is nearest the heat sink. The two
    // contacts of each MPPT are vertically paired, unlike the SOLIX rows.
    Block(0.,-Half,Base+SXT::pvZ,14.29,.89,6.51,0x979fa6);
    for(int J=0;J<4;++J)
    {
        const double X=SXT::pvX(J);
        for(int Pole:{-1,1})
        {
            const double Z=Base+SXT::pvZ+Pole*FSolixPort::separation;
            Beam(At(X,-Half,Z),At(X,SXT::pvSide,Z),1.99,Seal,true);
            Beam(At(X,SXT::pvSide+.22,Z),At(X,SXT::pvSide-.04,Z),1.76,Pole>0?0x953e32:Carbon,true);
            if(!Ready || !UsedInput(J))
                Beam(At(X,SXT::pvSide,Z),At(X,SXT::pvSide-.78,Z),1.52,Carbon,true);
            else Beam(At(X,SXT::pvSide-.036,Z),At(X,SXT::pvSide-.08,Z),1.08,Seal,true);
        }
    }
    // Grid gland, closed backup outlet and communications cover on the far cheek.
    for(double X:{-7.6,SXT::gridX,7.6})
    {
        const double Z=Base+SXT::gridZ;
        const double Diameter=X<0.?5.62:X>0.?3.45:3.88;
        Beam(At(X,Half-.7,Z),At(X,SXT::gridY,Z),Diameter,Carbon,true);
        Beam(At(X,SXT::gridY-.08,Z),At(X,SXT::gridY+.16,Z),Diameter*.82,Seal,true);
        if(X<0.)Block(X,SXT::gridY,Z+2.55,4.,1.01,.71,Steel);
    }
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
    Beam(At(SF::gridX,Half-.2,Base+9.85),At(SF::gridX,Half+1.19,Base+9.85),2.18,Carbon,true);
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
