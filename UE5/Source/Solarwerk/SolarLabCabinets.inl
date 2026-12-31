// Inside DeviceBody: centimetres, +X towards the back, +Y to the right.
// Illustration only. The physical connector count need not equal the tracker
// count. AC-coupled cabinets have no direct panel leads.
{
    const int ExtraAB=solar::standby::additionalAB3000X(TrialModel->key);
    const bool StackAC=IsTrial("sf2400ac") || ExtraAB>0;
    const bool MaxAC=IsTrial("sbmaxac");
    const int Group=solar::trialac::streamGroup(*TrialModel);
    const bool Multi=Group>=0;
    if(StackAC || MaxAC || Multi || IsTrial("streamac5000") || IsTrial("sf2400acplus"))
    {
        const int Store=StackAC?1:MaxAC?solar::solarbankMaxAC:Multi?Group:
            IsTrial("streamac5000")?0:2;
        // Clear the crossbar at X=15.2 cm on the deeper enclosures.
        const auto Seat=At(StackAC || MaxAC?StackBenchX:0.,0.,Plinth);
        if(G && (MaxAC || Multi))for(double S:{-1.,1.}){
            const double Width=Multi?TW*.5+3.-Span:8.;
            Block(-.5,S*(Span+Width*.5),Plinth-.43,38.,Width,.86,Zinc);
            if(Multi)Block(1.,S*(Span+Width-5.),Plinth*.5-.42,31.,3.,Plinth-.85,Iron);
        }
        ACStoreUnit(Store,Seat,Rot,Powered,StackAC?ExtraAB:B.packs);
        return;
    }

    const bool MixSmall=IsTrial("sf3000mixacplus"),MixPro=IsTrial("sf4000mixpro");
    if(MixSmall || MixPro || IsTrial("sf4000mixacplus"))
    {
        // A tall integrated unit stands in front of the rack. The short
        // service leads wrap around the left, clear of the cabinet.
        const double MixX=MixPro?MixBenchX(B):0.,Rear=MixX+TD*.5,Edge=TW*.5;
        if(G && MixPro){
            // End both rails at the existing front rim, clear of the
            // original support bars and the floor-level wire channel.
            constexpr double RimX=-19.67;
            const double EndX=MixX-TD*.5-.8,MidX=(EndX+RimX)*.5;
            // Leave an open slot above the indoor riser at x = -28 cm.
            const double TrayBack=std::min(RimX,Rear+.5);
            Block((EndX+TrayBack)*.5,0.,Plinth-.42,TrayBack-EndX,Span*2.,.84,Zinc);
            for(double S:{-1.,1.})Block(MidX,16.*S,Plinth-1.59,RimX-EndX,3.,1.5,Iron);
        }
        MixHousing(*TrialModel,At(MixX,0.,Plinth),Rot,Powered);
        // Use the same string grouping as the electrical calculation. A
        // single string may own several panel slots but only one DC pair.
        const int MixGroups=MixPro && G && Ready?solar::pvplan::mixSeries(B).groups:0;
        if(MixPro)for(int J=0;J<TrialModel->inputs;++J){
            const double X=MixX-4.2,Z=Plinth+TH*.774-6.6*J;
            Block(X,-Edge-.41,Z,2.62,.45,5.71,Graphite);
            for(double Pole:{-1.,1.}){
                const double H=Z+Pole*1.6;
                Beam(At(X,-Edge-.54,H),At(X,-Edge-1.38,H),2.13,Seal,true);
                Beam(At(X,-Edge-1.38,H),At(X,-Edge-1.78,H),1.94,Pole>0.?0xab4231:Steel,true);
                Beam(At(X,-Edge-1.78,H),At(X,-Edge-2.29,H),1.52,Carbon,true);
                if(J>=MixGroups)continue;
                const double Lane=-Edge-6.1-1.46*J+Pole*.43;
                const auto Corner=At(Rear+3.,Lane,H);
                Cord(At(X,-Edge-2.29,H),At(X,Lane,H),At(Rear,Lane,H),Corner,.54);
                Cord(Corner,At(Rear+8.,Lane,H),At(8.,Socket(J)+Pole,58.),At(2.,Socket(J)+Pole*.46,63.4),.54);
            }
        }
        return;
    }
}
{
    const bool Orbit=IsTrial("avocadoorbitm");
    const bool One=IsTrial("solakonone")||Orbit,Maxxi=IsTrial("maxxicharge5v2");
    const bool EET=IsTrial("solmate3"),Hoy=IsTrial("msa2");
    const bool First=IsTrial("sb1"),AC2=IsTrial("sb2ac"),Pro2=IsTrial("sb2pro");
    const bool Plus2=IsTrial("sb2plus"),Flow800=IsTrial("sf800pro"),Flow1600=IsTrial("sf1600acplus");
    const bool VenusA=IsTrial("venusa"),VenusD=IsTrial("venusd"),VenusE=IsTrial("venuse3"),Hi1920=IsTrial("hb1920ac");
    const bool Hyper=IsTrial("hallhyper2000"),Hub12=IsTrial("pvhub1200"),Hub20=IsTrial("pvhub2000");
    if(One || Maxxi || Hoy || EET || First || AC2 || Pro2 || Hyper || Hub12 || Hub20 ||
       Plus2 || Flow800 || Flow1600 || VenusA || VenusD || VenusE || Hi1920)
    {
        const double Edge=TW*.5,Front=-TD*.5,Back=TD*.5,TopZ=Plinth+TH;
        // The extra depth of the CCU lid needs clearance behind the rear
        // stand posts. Keep all four feet above the original plinth.
        const double Bias=Maxxi || VenusD?-4.:0.;
        for(double K:{-1.,1.}) for(double L:{-1.,1.})
            Block(Bias+K*(Back-(Maxxi || VenusD?7.:4.)),L*(Edge-4.),Plinth+.5,3.8,3.5,1.,Rubber);
        auto SideAC=[&](double X,double Y,double Z,bool Covered){
            const double D=Y>0.?1.:-1.;
            Beam(At(X,Y,Z),At(X,Y+D*1.1,Z),Covered?5.3:3.64,Carbon,true);
            Beam(At(X,Y+D*1.1,Z),At(X,Y+D*1.35,Z),Covered?4.7:2.88,Seal,true);
            if(Covered) Block(X,Y+D*1.32,Z+2.35,4.35,.65,.64,Steel);
            else for(double K:{-1.,0.,1.})
                Beam(At(X+K*.63,Y+D*1.33,Z+(K?.33:-.47)),At(X+K*.63,Y+D*1.48,Z+(K?.33:-.47)),.37,Silver,true);
        };
        auto SidePair=[&](int Lane,double X,double Y,double Z,double SpreadX,double SpreadZ){
            const double D=Y>0.?1.:-1.;
            const auto Exit=At(X,Y+D*3.1,Z);
            for(double K:{-1.,1.}){
                const double U=X+K*SpreadX,V=Z+K*SpreadZ;
                Beam(At(U,Y,V),At(U,Y+D*.68,V),2.08,Carbon,true);
                Beam(At(U,Y+D*.68,V),At(U,Y+D*1.04,V),1.82,K>0.?0xab4c3a:Steel,true);
                Beam(At(U,Y+D*1.04,V),At(U,Y+D*1.47,V),1.5,Seal,true);
                if(Lane>=0 && Lane<B.count)Beam(At(U,Y+D*1.47,V),Exit,.48,Carbon,true);
            }
            if(Lane>=0 && Lane<B.count)
                Cord(Exit,At(X,Y+D*9.,Z+3.),At(18.,Y+D*7.,62.),At(2.,Socket(Lane),63.4),.79);
        };
        if(VenusA || VenusD)
        {
            // The VENUS A has rear PV inputs. The D uses the deeper ribbed
            // MST-HI-2200 controller above one MST-E2.5ST-D, with side ports.
            const double Joint=TopZ-(VenusD?13.5:5.7),BodyH=Joint-Plinth-1.;
            const double FaceX=Bias+Front,RearX=Bias+Back;
            Case(Bias,0.,Plinth+1.+BodyH*.5,VenusD?32.:TD,TW,BodyH,1.14,VenusD?SlateGrey:Graphite);
            Block(Bias,0.,Joint+.15,TD-.9,TW-1.6,.3,Seal);
            const double HeadH=TopZ-Joint-(VenusD?1.32:.3);
            Case(Bias,0.,Joint+.3+HeadH*.5,TD,TW,HeadH,.72,Carbon);
            for(double K:{-1.,1.}){
                Block(Bias,K*Edge,Joint-BodyH*.4,12.,.24,2.4,Iron);
                Block(Bias,K*(Edge+.15),Joint-BodyH*.4,10.,.15,1.65,Seal);
            }
            if(VenusD){
                for(int J=0;J<29;J++) Block(FaceX+4.4+J*1.14,0.,TopZ-.53,.44,TW-1.4,1.06,Graphite);
                Mark("MARSTEK",FaceX-.11,-14.5,Joint+6.6,1.32,0.,Pearl);
                Disk(FaceX-.09,18.,Joint+6.6,.28,2.61,Steel);
                Disk(FaceX-.39,18.,Joint+6.6,.1,1.86,Light);
                SideAC(RearX-8.3,Edge,Joint+6.46,false);
                SideAC(RearX-3.1,Edge,Joint+6.46,true);
                for(int J=0;J<4;J++) SidePair(J,RearX-11.8+J*3.1,-Edge,Joint+6.56,0.,1.41);
            }else{
                Mark("MARSTEK",FaceX-.1,0.,Plinth+4.,1.1,0.,Silver);
                for(int J=-2;J<=2;J++) Block(FaceX-.05,J*4.8,TopZ-2.7,.14,4.6,.23,Light);
                for(int J=0;J<4;J++)for(double K:{-1.,1.}){
                    const double Y=.7+J*4.4,Z=TopZ-2.76+K*1.17;
                    Beam(At(RearX-.1,Y,Z),At(RearX+.66,Y,Z),1.85,Seal,true);
                    Beam(At(RearX+.66,Y,Z),At(RearX+1.23,Y,Z),1.52,K>0.?Steel:Carbon,true);
                    if(J<B.count) Cord(At(RearX+1.23,Y,Z),At(22.,Y,Z),At(23.,Socket(J),60.),At(2.,Socket(J)+K*.45,63.4),.52);
                }
                for(double Y:{-15.,-9.}) Beam(At(RearX-.1,Y,TopZ-2.77),At(RearX+1.,Y,TopZ-2.77),4.3,Seal,true);
            }
        }
        else if(Flow800 || Flow1600)
        {
            // The first 800 Pro has a narrow, upright body. The 1600 AC+
            // stands on an AB2000X and accepts no direct PV connections.
            const double Joint=TopZ-(Flow800?8.9:8.6),Lower=Plinth+1.;
            const double Split=Flow1600?Plinth+29.2:Lower;
            if(Flow1600){
                Case(0.,0.,(Lower+Split)*.5,22.4,38.8,Split-Lower,1.21,0xa8aab0);
                for(double K:{-1.,1.}) Block(0.,K*19.42,Split-4.8,10.6,.3,2.37,Graphite);
                Mark("ZENDURE", -11.31,0.,Lower+4.1,.98,0.,Pearl);
            }
            Case(0.,0.,(Split+Joint)*.5,TD-.78,TW-.78,Joint-Split,1.16,0x9fa1a8);
            Case(0.,0.,Joint+4.,TD,TW,7.86,.75,0xb7b9be);
            Block(0.,0.,Joint+.1,TD-.97,TW-.94,.27,Steel);
            for(int J=-14;J<=14;J++) Block(0.,J*(TW-2.4)/28.,TopZ-.52,TD-1.84,.39,1.04,0x8e949a);
            Mark("ZENDURE",Front-.1,-.31*TW,Joint+4.3,.81,0.,Graphite);
            Cap(Front-.03,0.,Joint+4.3,.27,8.7,2.6,.98,Screen);
            for(int J=-2;J<=2;J++) Block(Front-.19,J*1.21,Joint+4.3,.12,.87,.41,Light);
            Disk(Front-.07,.31*TW,Joint+4.3,.17,1.62,Carbon);
            Disk(Front-.28,.31*TW,Joint+4.3,.06,1.09,Light);
            if(Flow800){
                for(int J=0;J<4;J++) SidePair(J,(J-1.5)*4.7,Edge,Joint+4.3,0.,1.21);
                SideAC(4.4,-Edge,Joint+4.33,false);
            }else{
                const auto Port=solar::labGridPort(*TrialModel);
                SideAC(Port.x,Port.side*Edge,Plinth+Port.height,false);
                Block(0.,Edge,Joint+4.1,8.64,.27,3.8,Graphite);
                Block(1.82,Edge+.18,Joint+4.1,2.71,.19,1.79,Seal);
            }
            SideAC(-3.23,-Edge,Joint+4.33,true);
        }
        else if(VenusE || Hi1920)
        {
            const double BodyH=TH-1.,Mid=TopZ-BodyH*.5;
            const auto Port=solar::labGridPort(*TrialModel);
            SideAC(Port.x,Port.side*Edge,Plinth+Port.height,false);
            if(VenusE){
                // Front glass and recessed indicator rail. The two ports at
                // the right are the grid connector and the covered EPS outlet.
                Case(.32,0.,Mid,TD-.64,TW,BodyH,1.76,Graphite);
                Cap(Front+.51,0.,Mid,1.02,TW-.48,BodyH-.37,1.55,Screen);
                Block(Front-.06,0.,TopZ-15.,.11,TW-.8,.22,Steel);
                Block(Front-.08,0.,TopZ-8.7,.19,20.07,.42,Carbon);
                for(int J=-4;J<=4;J++) Block(Front-.21,J*2.15,TopZ-8.7,.09,1.72,.24,Light);
                Mark("MARSTEK",Front-.15,0.,Plinth+6.,1.2,0.,Pearl);
                SideAC(3.12,Edge,TopZ-7.9,true);
                for(double X:{-2.6,2.6}) Beam(At(X,-Edge,TopZ-7.9),At(X,-Edge-.67,TopZ-7.9),2.1,Iron,true);
            }else{
                // HB-1920-AC-SV. Chamfered side caps, centre display and
                // separate mains and off-grid cable glands.
                Case(0.,0.,Mid,TD,TW-4.,BodyH,1.21,Silver);
                for(double K:{-1.,1.}) Case(0.,K*(Edge-1.24),Mid,TD-.02,2.48,BodyH-.02,.73,Graphite);
                Block(Front+.18,0.,TopZ-2.,.57,TW-4.81,.82,Seal);
                Block(Front-.13,0.,TopZ-2.,.12,24.,.29,Light);
                Cap(Front-.05,0.,TopZ-6.2,.26,15.1,3.95,.49,Screen);
                for(int J=-3;J<=3;J++) Block(Front-.2,J*1.69,TopZ-6.2,.09,.79,.69,Light);
                Mark("HOYMILES",Front-.14,0.,Plinth+4.4,1.18,0.,Graphite);
                SideAC(Port.x,Edge,TopZ-11.2,true);
                Beam(At(1.,Edge,Plinth+5.),At(1.,Edge+.52,Plinth+5.),1.81,Seal,true);
            }
        }
        else if(One)
        {
            // WF2000M: plain face, one status mark, finned top and sides.
            Case(-2.8,0.,Plinth+.5+TH*.5,TD-5.6,TW-1.6,TH-1.,.68,0x35383e);
            Block(Front+.47,0.,Plinth+.5+TH*.5,1.,TW,TH-1.2,Orbit?0x85878a:0x44484d);
            if(Orbit){
                // Orbit-M has a dark lower strip and an embossed emblem.
                Block(Front-.05,0.,Plinth+2.8,.12,TW,3.6,0x28282a);
                Disk(Front-.11,-17.6,TopZ-4.7,.14,2.4,Steel);
                Disk(Front-.23,-17.6,TopZ-4.7,.14,2.,0x85878a);
                Disk(Front-.35,-17.6,TopZ-4.9,.14,1.,Steel);
                Beam(At(Front-.23,-18.48,TopZ-4.1),At(Front-.23,-16.6,TopZ-2.2),.35,Steel,true);
            }
            Beam(At(Front-.11,Edge-1.8,Plinth+4.),At(Front-.11,Edge-2.5,Plinth+3.),.26,Light,true);
            Beam(At(Front-.11,Edge-2.2,Plinth+3.1),At(Front-.11,Edge-2.6,Plinth+2.),.23,Light,true);
            Case(Back-3.17,0.,Plinth+.5+TH*.5,6.32,TW-2.8,TH-2.8,.74,Graphite);
            for(int J=0;J<19;J++)Block(J-7.,0.,TopZ, .31,TW-2.,.19,Iron);
            for(double D:{-1.,1.})for(int J=-14;J<=14;J++){
                const double U=J*.692-2.57;
                Block(U,D*(Edge-.44),Plinth+10.56,.31,.89,18.75,SlateGrey);
                Block(U,D*(Edge-.44),TopZ-2.1,.31,.89,4.2,SlateGrey);
            }
            Block(-11.39,0.,TopZ,3.29,40.,.29,Carbon);
            Block(-11.39,Orbit?16.3:12.1,TopZ+.21,2.38,Orbit?2.9:10.94,.18,Screen);
            if(Orbit){
                Beam(At(-11.2,13.9,TopZ),At(-11.2,13.9,TopZ+.3),.8,Silver,true);
                Beam(At(-11.2,12.9,TopZ),At(-11.2,12.9,TopZ+.3),.4,Light,true);
            }else for(int J=0;J<5;J++)Block(-11.39,10.4+J*.8,TopZ+.32,.94,.46,.12,Light);
            Beam(At(-11.3,-16.5,TopZ),At(-11.3,-16.5,TopZ+.31),2.11,Silver,true);
            for(int J=0;J<4;J++)SidePair(J,Back-3.14,-Edge+1.4,TopZ-(Orbit?3.8+J*3.72:3.3+J*3.4),1.31,.72);
            SideAC(Back-3.14,Edge-1.4,TopZ-6.4,false);
            SideAC(Back-3.14,Edge-1.4,Plinth+7.1,true);
            // Wi-Fi/vent towards the rear, LAN/USB towards the fins.
            for(double K:{-1.,1.})for(double H:{5.1,8.6})
                Beam(At(Back-3.14+K*1.4,-Edge+1.5,Plinth+H),At(Back-3.14+K*1.4,-Edge+.49,Plinth+H),2.,Silver,true);
            Beam(At(Back-1.74,-Edge+.5,Plinth+8.6),At(Back-1.74,-Edge-2.1,Plinth+8.6),1.2,Seal,true);
            Beam(At(Back-1.74,-Edge+.5,Plinth+5.1),At(Back-1.74,-Edge+.23,Plinth+5.1),1.4,Graphite,true);
            Block(Back-4.54,-Edge+.42,Plinth+8.6,1.3,.24,.9,Seal);
            Block(Back-4.54,-Edge+.42,Plinth+5.1,1.3,.24,.6,Seal);
            Block(Back-4.54,-Edge+.26,Plinth+5.1,.9,.13,.2,Silver);
            Beam(At(Back-3.14,-Edge+1.5,Plinth+2.8),At(Back-3.14,-Edge+.5,Plinth+2.8),1.,Silver,true);
        }
        else if(Maxxi)
        {
            // M-5.0, three DC pairs and the 2300 W CCU V2 with domed fins.
            const double Joint=TopZ-11.3,FaceX=Bias+Front,RearX=Bias+Back;
            Case(Bias,0.,Plinth+19.5,TD,TW,37.,1.95,0x495963);
            Case(Bias,0.,Joint+4.9,35.,35.,8.7,1.45,0x52636c);
            Block(Bias,0.,Joint+.44,34.,34.,.89,Seal);
            Block(Bias,0.,TopZ-2.,35.,35.,1.7,Carbon);
            for(int J=-13;J<=13;J++){
                const double Rise=.7+.9*std::cos(J*.115);
                Block(Bias,J*1.2,TopZ-1.6+Rise*.5,33.3,.51,Rise,Seal);
            }
            Cap(Bias-17.52,0.,Joint+4.8,.26,28.15,6.6,3.11,Screen);
            Mark("MAXXISUN",Bias-17.76,6.5,Joint+4.81,1.17,0.,White);
            for(int J=0;J<5;J++)Block(Bias-17.73,-8.+J*1.2,Joint+4.8,.18,.81,1.25,Light);
            Mark("MAXXISUN",FaceX-.15,-11.6,Joint-3.,.81,0.,White);
            Block(FaceX-.09,-2.62,Joint-3.,.17,12.8,.76,0x00805a);
            for(int J=0;J<10;J++)Block(FaceX-.09,4.37+J,Joint-3.,.17,.64,.76,0x00805a);
            Cap(FaceX-.12,0.,Joint-12.4,.34,12.1,5.9,.55,Screen);
            Disk(FaceX-.12,0.,Joint-18.9,.32,2.6,Light);
            Disk(FaceX-.44,0.,Joint-18.9,.12,1.99,Silver);
            for(int J=-12;J<=12;J++)Block(RearX+.34,1.1*J,Plinth+27.4,1.,.4,16.1,Steel);
            Block(RearX+.5,0.,Plinth+13.2,1.3,4.8,9.5,Seal);
            Block(RearX+1.2,0.,Plinth+14.8,.9,1.5,2.3,Silver);
            Beam(At(RearX,0.,Plinth+5.7),At(RearX+.6,0.,Plinth+5.7),2.,Seal,true);
            Beam(At(RearX+.6,0.,Plinth+5.7),At(RearX+.75,0.,Plinth+5.7),1.4,Silver,true);
            for(int J=0;J<3;J++){
                const double V=Plinth+16.1-J*5.2;
                for(double D:{-1.,1.}){
                    Beam(At(RearX,D*10.5,V),At(RearX+1.16,D*10.5,V),2.,D>0.?Silver:0xa55239,true);
                    Beam(At(RearX+1.,D*10.5,V),At(RearX+1.4,D*10.5,V),1.68,Seal,true);
                    if(J<B.count)Cord(At(RearX+1.36,D*10.5,V),At(27.,D*9.,V+1.),At(26.,Socket(J),60.),At(2.,Socket(J),63.4),.55);
                }
            }
            for(double K:{-1.,1.}){
                Block(RearX+.2,K*6.,Plinth+5.7,.6,3.6,3.6,Graphite);
                Beam(At(RearX,K*6.,Plinth+5.7),At(RearX+1.4,K*6.,Plinth+5.7),3.,Seal,true);
                for(double D:{-1.,1.})for(double A:{-1.,1.})
                    Beam(At(RearX+1.4,K*6.+D*.5,Plinth+5.7+A*.5),At(RearX+1.55,K*6.+D*.5,Plinth+5.7+A*.5),.4,Silver,true);
            }
            for(double K:{-12.8,0.,6.3,12.8})
                Beam(At(Bias+17.,K,Joint+4.5),At(Bias+19.,K,Joint+4.5),K?3.2:5.58,Seal,true);
            Cord(At(RearX+1.37,-6.,Plinth+5.7),At(24.,-5.,Plinth+6.),At(23.,-11.,Joint+4.),At(Bias+18.,-12.8,Joint+4.5),1.14);
            Block(Bias+19.,0.,Joint+7.,.9,4.4,.8,Iron);
            Block(Bias+18.9,12.8,Joint+4.5,1.4,5.3,2.7,Seal);
            for(double K:{-1.,0.,1.}){
                Beam(At(Bias+19.57,12.8+1.2*K,Joint+4.5),At(Bias+19.77,12.8+1.2*K,Joint+4.5),.5,Silver,true);
                Beam(At(Bias+19.,6.3+.6*K,Joint+(K?4.1:5.1)),At(Bias+19.2,6.3+.6*K,Joint+(K?4.1:5.1)),.4,Silver,true);
            }
            // The grid socket sits where the shared AC lead ends (Y -8.5,
            // 4.4 cm above the joint), so the plug is seated in it instead
            // of overlapping the neighbouring boss.
            for(double K:{-8.5,-5.3})
                Beam(At(Bias+17.4,K,Joint+4.4),At(Bias+18.7,K,Joint+4.4),2.8,Graphite,true);
            Block(Bias+18.7,-5.3,Joint+4.4,.2,1.6,1.,Seal);
            Beam(At(Bias+17.5,-9.6,Joint+7.8),At(Bias+18.,-9.6,Joint+7.8),2.4,Steel,true);
            Beam(At(Bias+17.5,8.2,Joint+2.2),At(Bias+18.,8.2,Joint+2.2),.8,Seal,true);
            Beam(At(Bias+17.,-7.9,Joint+6.4),At(Bias+19.,-7.9,Joint+6.4),1.2,Seal,true);
            Beam(At(Bias+19.,-7.9,Joint+6.4),At(Bias+19.,-7.9,Joint+13.7),.97,Carbon,true);
        }
        else if(EET || Hoy)
        {
            const double CenterZ=Plinth+TH*.5+.5;
            // Let the MS-A2 end caps own the top and bottom faces.
            Case(0.,0.,CenterZ,TD,TW,TH-(Hoy?1.3:1.),Hoy?1.32:2.3,Hoy?0xc6c9cd:Graphite);
            if(Hoy){
                // MS-A2 manual, product overview: black end caps, two marked
                // keys, three status lamps, then a four-bar battery symbol.
                // https://www.hoymiles.com/statics/5/hoymiles/picture/User-Manual_MS_A2_Global_EN_REV1.4.pdf
                for(double V:{Plinth+1.48,TopZ-.48})Case(0.,0.,V,TD+.04,TW+.04,.96,.41,Carbon);
                for(double K:{-1.,1.})Block(Front+.03,K*(Edge-1.),CenterZ,.37,.7,TH-2.8,Graphite);
                const double DisplayZ=TopZ-13.8;
                Cap(Front-.04,0.,DisplayZ,.22,6.8,16.8,.55,Seal);
                for(double H:{5.6,2.3}){
                    Disk(Front-.13,0.,DisplayZ+H,.16,2.18,Steel);
                    Disk(Front-.28,0.,DisplayZ+H,.1,1.94,Screen);
                }
                Disk(Front-.37,0.,DisplayZ+5.6,.06,1.04,Pearl);
                Disk(Front-.42,0.,DisplayZ+5.6,.06,.77,Screen);
                Block(Front-.46,0.,DisplayZ+6.04,.1,.49,.38,Screen);
                Block(Front-.51,0.,DisplayZ+6.,.08,.14,.61,Pearl);
                for(int J=0;J<6;J++){
                    const double T=J*1.0471975512;
                    Disk(Front-.37,.46*std::cos(T),DisplayZ+2.3+.46*std::sin(T),.07,.31,Pearl);
                }
                Disk(Front-.37,0.,DisplayZ+2.3,.09,.92,Pearl);
                Disk(Front-.46,0.,DisplayZ+2.3,.055,.49,Screen);
                for(int J=-1;J<=1;J++)Disk(Front-.14,1.3*J,DisplayZ-1.42,.12,.43,Light);
                Cap(Front-.19,0.,DisplayZ-5.1,.12,1.78,2.9,.13,Silver);
                Cap(Front-.27,0.,DisplayZ-5.1,.1,1.54,2.62,.11,Screen);
                Block(Front-.2,0.,DisplayZ-3.54,.12,.8,.25,Silver);
                for(int J=0;J<4;J++)Block(Front-.32,0.,DisplayZ-6.02+J*.61,.09,1.12,.38,Light);
                Mark("HOYMILES",Front-.08,0.,Plinth+5.7,1.12,0.,White);
                Block(0.,-Edge,TopZ-11.5,13.5,.15,10.,Iron);
                for(double K:{-1.,1.})for(double D:{-1.,1.})
                    Beam(At(D*6.1,-Edge,TopZ-11.5+K*4.4),At(D*6.1,-Edge-.2,TopZ-11.5+K*4.4),.4,Silver,true);
                Block(0.,-Edge-.04,TopZ-23.7,11.8,.14,9.85,Silver);
                Block(0.,-Edge-.12,TopZ-23.7,11.35,.09,9.4,0xbec1c5);
                SideAC(2.1,-Edge,TopZ-10.,false);
                SideAC(-3.1,-Edge,TopZ-13.4,!DualMS || Cabinet!=0);
                if(DualMS && Cabinet==0)
                {
                    // Loop from the accessory port of the first unit to the
                    // input on the second. Both ports face their own left side.
                    const double StartY=-Edge-3.85,EndY=58.-Edge-3.85;
                    const double ZA=TopZ-13.4,ZB=TopZ-10.;
                    const FVector LeadA=At(-3.1,StartY,ZA),LeadB=At(2.1,EndY,ZB);
                    Beam(At(-3.1,-Edge-1.42,ZA),LeadA,2.4,Carbon,true);
                    Beam(At(2.1,58.-Edge-1.42,ZB),LeadB,2.4,Carbon,true);
                    const FVector LowA=At(-14.,StartY,ZA-9.),LowB=At(-14.,EndY,ZB-9.);
                    Cord(LeadA,At(-3.1,StartY-3.,ZA),At(-14.,StartY-5.,ZA-6.),LowA,1.08,10,Graphite);
                    Cord(LowA,At(-14.,StartY+15.,ZA-17.),At(-14.,EndY-15.,ZB-17.),LowB,1.08,14,Graphite);
                    Cord(LowB,At(-14.,EndY+1.,ZB-5.),At(2.1,EndY-4.,ZB),LeadB,1.08,12,Graphite);
                }
                Beam(At(Back,0.,Plinth+11.7),At(Back+.81,0.,Plinth+11.7),3.52,Steel,true);
            } else {
                Cap(Front+.78,0.,CenterZ,2.,TW,TH-1.,2.,Pearl);
                Mark("EET",Front-.41,0.,Plinth+6.5,1.98,0.,Steel);
                for(double D:{-1.,1.}){
                    Block(1.5,D*Edge,Plinth+18.2,8.2,.26,24.,Seal);
                    for(double K:{-1.,1.})Beam(At(1.6,D*Edge,Plinth+18.2+K*10.1),At(1.6,D*(Edge+.28),Plinth+18.2+K*10.1),.6,Silver,true);
                }
                Block(.7,Edge+.07,TopZ-23.4,2.3,.2,1.3,Iron);
                Block(.7,Edge+.17,TopZ-23.4,1.2,.14,.5,Seal);
                Beam(At(Back,-13.,Plinth+11.1),At(Back+.62,-13.,Plinth+11.1),1.9,Steel,true);
                Beam(At(Back+.62,-13.,Plinth+11.1),At(Back+.82,-13.,Plinth+11.1),.8,Silver,true);
                Block(Back,0.,Plinth+5.3,.2,11.4,3.5,Pearl);
                Beam(At(1.,Edge,TopZ-8.),At(1.,Edge+.37,TopZ-8.),3.09,Silver,true);
                for(int J=0;J<6;J++)Beam(At(1.,Edge,TopZ-12.4-J*1.6),At(1.,Edge+.32,TopZ-12.4-J*1.6),.65,Light,true);
                for(double K:{-1.,1.}){
                    Beam(At(Back,K*4.9,Plinth+11.1),At(Back+.72,K*4.9,Plinth+11.1),5.26,Carbon,true);
                    Beam(At(Back+.72,K*4.9,Plinth+11.1),At(Back+.86,K*4.9,Plinth+11.1),4.4,Seal,true);
                    for(double T:{-1.,1.})Beam(At(Back+.86,K*4.9+T*.95,Plinth+11.1),At(Back+1.,K*4.9+T*.95,Plinth+11.1),.54,Steel,true);
                }
                Beam(At(Back,12.6,Plinth+11.1),At(Back+1.12,12.6,Plinth+11.1),2.51,Seal,true);
            }
            for(int J=-16;J<=16;J++)Block(Back+.52,J,Plinth+(Hoy?29.6:35.05),1.12,.35,Hoy?26.4:35.1,Steel);
        }
        else if(First || AC2 || Pro2 || Plus2)
        {
            const double Width=TW*(First?.643:.717),Rise=TH-1.;
            const double Crease=Rise*(First?.665:.55),GlassH=First?.6:2.;
            const double Lower=Plinth+1.,Upper=Rise-Crease-GlassH;
            const double Belt=Lower+Crease+.5*GlassH;
            Case(.52,0.,TopZ-Rise*.5,TD-2.08,First?TW-9.6:TW,First?Rise-.18:Rise,.53,0x51545b);
            PressedSheet(Front+.75,0.,Lower+Crease*.5,Width,Crease,-1.5/Crease,0x50535a);
            PressedSheet(Front+.75,0.,TopZ-Upper*.5,Width,Upper,1.5/Upper,First?0x777980:0x99989a);
            Block(Front,0.,Belt,.22,Width,GlassH,Screen);
            for(double D:{-1.,1.}){
                // Continue the folded side as one inclined plane. The old
                // eight parallel steps produced a jagged vertical highlight.
                const double Wing=(TW-Width)*.5;
                constexpr int Strips=24;
                const double Strip=Wing/Strips;
                const double ReturnWidth=std::hypot(Wing,1.5)/Strips;
                const auto Fold=Rot*FQuat(FVector::UpVector,-D*std::atan2(1.5,Wing));
                for(int J=0;J<Strips;J++){
                    const double U=(J+.5)/Strips;
                    const double H=Crease*(1.-U),V=Upper*(1.-U),Y=D*(Width*.5+Wing*U);
                    PressedSheet(Front+.75*(1.+U),Y,Lower+H*.5,Strip,H,-1.5/Crease,0x50535a);
                    PressedSheet(Front+.75*(1.+U),Y,TopZ-V*.5,Strip,V,1.5/Upper,First?0x777980:0x99989a);
                    Part(At(Front+1.5*U,Y,Lower+(Rise+H-V)*.5),{.25,ReturnWidth,Rise-H-V+.03},0x6c7077,Fold);
                }
                Block(0.,D*(Edge-3.3),TopZ,.73*TD,2.75,.12,Steel);
            }
            if(First){
                // The original E1600 uses a small pill in the sloped silver
                // panel above the fold. Put the key and lamps on its surface.
                const double KeyX=Front+1.5*(2.04-GlassH*.5)/Upper-.21;
                Cap(KeyX,0.,Belt+2.04,.42,5.78,1.62,.77,Steel);
                for(int J=0;J<4;J++)Disk(KeyX-.2,(J-1.5)*.6,Belt+2.04,.09,.32,Light);
                for(double D:{-1.,1.}){
                    Disk(KeyX-.19,D*2.15,Belt+2.04,.15,1.1,Screen);
                    Disk(KeyX-.33,D*2.15,Belt+2.04,.08,.82,Silver);
                    Block(0.,D*(Edge-3.3),TopZ-1.5,TD-2.5,6.6,3.,Steel);
                    Block(0.,D*(Edge-2.9),Lower+3.1,TD-2.6,5.8,6.2,Steel);
                    Block(0.,D*(Edge-3.4),Lower+18.8,18.5,3.1,3.4,Carbon);
                    for(double K:{-1.,1.})Block(K*(Back-2.3),D*(Edge-.85),TopZ-Rise*.5,1.6,1.6,Rise-.8,Steel);
                    Part(At(0.,D*(Edge-2.5),Lower+11.85),{20.2,.22,std::hypot(4.6,11.5)},SlateGrey,
                        Rot*FQuat(FVector::ForwardVector,D*std::atan2(4.6,11.5)));
                    for(int J=-3;J<=3;J++)Block(J*2.4,D*(Edge-3.3),TopZ+.062,.8,3.9,.105,Carbon);
                }
                Mark("ANKER",Front+1.33-1.5*10.6/Crease,0.,Lower+10.6,2.,-1.5/Crease,Pearl);
                Mark("S O L I X",Front+1.33-1.5*8.6/Crease,0.,Lower+8.6,1.,-1.5/Crease,Pearl);
                // E1600 Overview. Separate recessed input and output bays.
                for(int J=0;J<3;J++)for(double D:{-1.,1.}){
                    const double S=J==2?1.:-1.,X=(J==2?0.:(.5-J)*6.8)+D*1.7;
                    const auto Tip=At(X,S*(Edge-1.4),Lower+14.6);
                    Beam(At(X,S*(Edge-2.6),Lower+17.5),Tip,1.6,Seal,true);
                    Beam(At(X,S*(Edge-2.6),Lower+17.5),At(X,S*(Edge-2.34),Lower+16.86),2.,Steel,true);
                    if(J<2 && J<B.count){
                        const auto Corner=At(X,-Edge-5.,Lower+13.);
                        Cord(Tip,At(X,-Edge,Lower+11.),At(X,-Edge-3.,Lower+11.),Corner,.46,6);
                        Cord(Corner,At(X,-Edge-7.,Lower+19.),At(18.,-Edge-7.,62.),At(2.,Socket(J)+D*.39,63.4),.49);
                    }
                }
            } else {
                Block(Front-.16,0.,Belt,.14,23.3,.3,Light);
                for(double D:{-1.,1.}){
                    Disk(Front-.11,D*15.1,Belt,.17,1.12,Light);
                    Block(-3.1,D*Edge,TopZ-4.4,11.8,.2,3.17,Seal);
                    Block(8.3,D*Edge,TopZ-Rise*.5,7.1,.38,Rise-.27,Carbon);
                }
                Mark("ANKER",Front+1.3-4.35/Upper,0.,TopZ-2.9,2.,1.5/Upper,Pearl);
                Mark("S O L I X",Front+1.3-7.05/Upper,0.,TopZ-4.7,1.,1.5/Upper,Pearl);
                Mark("SOLARBANK 2",Front+1.34-1.5*2.3/Crease,0.,Lower+2.3,.66,-1.5/Crease,Pearl);
                Block(Front+1.31-1.5*1.3/Crease,0.,Lower+1.3,.15,2.6,.9,Carbon);
                Mark(AC2?"AC":Plus2?"PLUS":"PRO",Front+1.17-1.5*1.3/Crease,0.,Lower+1.3,.55,-1.5/Crease,Pearl);
                for(int J=-17;J<=17;J++)Block(Back+.36,J*1.2,TopZ-Rise*.5,.92,.32,Rise-.9,Steel);
                for(int J=0;J<TrialModel->inputs;J++)
                {
                    const double Drop=AC2 || Plus2 ? 7.2*(J+1) : 3.4+5.*J;
                    Part(At(8.7,-Edge-.23,TopZ-Drop-.55),{6.34,.12,2.16},Steel,
                        Rot*FQuat(FVector::RightVector,std::atan2(1.8,2.6)));
                    SidePair(J,8.3,-Edge-.27,TopZ-Drop,-1.3,.9);
                }
                for(double K:{-1.,1.})if(AC2 || K>0.)
                    Beam(At(8.3-K*.6,-Edge,Lower+1.9),At(8.3-K*.6,-Edge-.6,Lower+1.9),.94,Silver,true);
                SideAC(8.3,Edge,TopZ-6.9,false);
                if(AC2){
                    Block(8.3,Edge+.5,Lower+7.5,5.5,.9,8.6,Steel);
                    Block(8.3,Edge+.98,Lower+7.5,4.7,.22,7.3,Seal);
                }else SideAC(8.3,Edge,Lower+6.3,true);
            }
        }
        else
        {
            // AB1000 / AB2000 incl. fold-away handles and lid. Keep the
            // wall controller forward of the short stand's terminal rail.
            const double Joint=TopZ-(Hyper?7.8:29.6),H=Joint-Plinth-1.;
            Case(0.,0.,Plinth+1.+H*.5,20.,35.,H,.87,0x989da3);
            Block(0.,0.,Joint-.44,20.,35.,.87,Alloy);
            for(double D:{-1.,1.}){
                Block(0.,0.,Plinth+1.+H*(.50+D*.215),20.03,35.04,.14,Steel);
                for(double K:{-1.,1.}){
                    Block(K*5.7,D*18.,Joint-5.7,.74,.72,4.,Alloy);
                    Beam(At(K*5.7,D*17.3,Joint-4.),At(K*5.7,D*18.5,Joint-4.),2.2,Steel,true);
                    Beam(At(K*8.6,D*16.1,Joint-.1),At(K*8.6,D*16.1,Joint+.04),.6,Steel,true);
                }
                Block(0.,D*18.,Joint-7.6,12.06,.83,.88,Alloy);
                Block(0.,D*18.,Joint-7.6,8.09,1.14,1.24,Carbon);
            }
            Block(0.,11.9,Plinth+1.,5.2,5.2,.12,Steel);
            Beam(At(0.,11.9,Plinth+1.),At(0.,11.9,Plinth+.88),3.8,Carbon,true);
            Mark("ZENDURE",-10.15,0.,Plinth+1.+H*.519,1.64,0.,Pearl);
            if(!Hub12)Mark("SUPERCHARGED",-10.15,0.,Plinth+1.+H*.462,.73,0.,Pearl);
            Mark(Hub12?"AB 1000":"AB 2000",-10.15,0.,Plinth+1.+H*.127,.86,0.,Pearl);
            if(Hyper){
                Case(0.,0.,Joint+3.9,TD,TW,7.8,.85,0x95999f);
                Block(0.,0.,Joint+.45,TD-.38,TW-.38,.88,Graphite);
                for(int J=-16;J<=16;J++)Block(0.,J,TopZ-.04,TD-3.3,.32,.16,0x81878d);
                Mark("ZENDURE",Front-.17,-11.1,Joint+4.37,1.09,0.,Pearl);
                Mark("SUPERCHARGED",Front-.17,-11.1,Joint+3.17,.54,0.,Pearl);
                Block(Front-.06,0.,TopZ-1.4,.15,TW-1.9,.4,Graphite);
                Cap(Front-.09,0.,Joint+.9,.19,TW*.64,1.7,.78,Seal);
                Block(Front-.22,0.,Joint+.6,.1,TW*.596,.9,Light);
                Disk(Front,11.3,Joint+4.37,.25,2.4,Carbon);
                Beam(At(1.4,Edge-.1,Joint+2.6),At(1.4,Edge+.47,Joint+2.6),2.6,Steel,true);
                // Hyper 2000 §5.2. The rear moulding carries two staggered
                // rows of four tails. Keep them behind the battery case.
                Block(Back+.7,9.9,Joint+2.2,1.6,9.6,3.3,Steel);
                Block(Back+.7,-11.6,Joint+2.2,1.6,3.5,3.3,Steel);
                auto HyperTail=[&](double Y,double Drop,bool GridTail){
                    const double EndZ=Joint-Drop,X=Back+3.1,StartZ=Joint+1.7;
                    const double Diameter=GridTail?2.2:1.,Length=GridTail?3.7:2.3;
                    Beam(At(Back+1.3,Y,StartZ),At(Back+2.1,Y,StartZ),Diameter*.9,Seal,true);
                    Cord(At(Back+1.9,Y,StartZ),At(X+.8,Y,StartZ),At(X,Y,Joint-2.),At(X,Y,EndZ+Length),Diameter*.49,6);
                    Beam(At(X,Y,EndZ+Length),At(X,Y,EndZ),Diameter,Seal,true);
                    Beam(At(X,Y,EndZ+Length*.72),At(X,Y,EndZ+Length*.72-.35),Diameter*1.08,Steel,true);
                    return At(X,Y,EndZ);
                };
                for(int J=0;J<4;J++)for(double D:{-1.,1.}){
                    const double Y=6.3+2.4*J+.6*D;
                    const auto Tip=HyperTail(Y,J<2?13.2:9.5,false);
                    if(J<B.count){
                        const auto Return=At(Back+6.,Y,Joint-7.);
                        Cord(Tip,At(Back+3.1,Y,Joint-17.),At(Back+6.,Y,Joint-17.),Return,.49,6);
                        Cord(Return,At(Back+6.,Y,Joint+9.),At(17.,Socket(J),62.),At(2.,Socket(J)+D*.39,63.4),.49);
                    }
                }
                HyperTail(-11.6,9.5,true);
            } else {
                constexpr double Wall=-8.02;
                const double FX=Wall-3.2;
                Case(Wall,0.,TopZ-12.3,6.4,TW,24.6,1.17,Hub20?0x70747b:0x43474d);
                for(double V:{4.7,8.8,15.8,19.9})Block(FX,0.,TopZ-V,.14,TW-.8,.19,Graphite);
                for(double K:{-1.,1.}){
                    Block(Wall+3.3,K*12.9,TopZ-14.9,.69,2.39,29.4,Steel);
                    Block(Wall+1.4,K*(Edge+.4),TopZ-12.3,.6,1.6,20.6,Steel);
                    for(double V:{1.4,11.9,23.2})Pin(FX-.08,K*(Edge-1.4),TopZ-V,.73);
                    for(double V:{.7,23.9})Pin(FX-.08,K*5.3,TopZ-V,.73);
                }
                Mark("ZENDURE",FX-.15,0.,TopZ-11.7,1.52,0.,White);
                Mark(Hub20?"SUPERCHARGED":"SMART PVHUB 1200",FX-.15,0.,TopZ-13.5,.72,0.,Pearl);
                if(Hub20)Mark("HUB 2000",FX-.15,0.,TopZ-6.6,.93,0.,Pearl);
                for(int J=-1;J<=1;J++)Disk(FX-.06,2.1*J,TopZ-17.2,.12,.43,Light);
                Block(FX-.11,0.,TopZ-18.2,.18,1.56,.89,0x46aa8e);
                // Hub 2000 §5.2. The two DC outputs project from the
                // right cheek, the four PV leads from the opposite side.
                for(int J=-1;J<2;J++)for(double D:{-1.,1.}){
                    const double S=J<0?1.:-1.,Z=TopZ-6.4-(J==1?11.9:0.)+D*2.6;
                    const double Y=S*(Edge+10.1);
                    Beam(At(Wall,S*Edge,Z),At(Wall,S*(Edge+.94),Z),1.4,Graphite,true);
                    Cord(At(Wall,S*(Edge+.8),Z),At(Wall,S*(Edge+4.),Z-1.1),
                         At(Wall,S*(Edge+6.),Z-1.1),At(Wall,S*(Edge+8.1),Z),.56,6);
                    Beam(At(Wall,S*(Edge+8.1),Z),At(Wall,Y,Z),1.43,Seal,true);
                    Beam(At(Wall,Y-S*.53,Z),At(Wall,Y-S*.26,Z),1.59,Steel,true);
                    if(J>=0 && J<B.count)Cord(At(Wall,Y,Z),At(Wall,Y+S*6.,Z),At(18.,Y,62.),At(2.,Socket(J)+D*.39,63.4),.49);
                }
                Beam(At(Wall,-8.2,Joint+5.),At(Wall,-8.2,Joint+2.09),1.,Seal,true);
                Beam(At(Wall,10.2,Joint+5.),At(Wall,10.2,Joint+3.),2.84,Carbon,true);
                Beam(At(0.,11.9,Joint),At(0.,11.9,Joint+1.32),3.03,Carbon,true);
                Cord(At(Wall,10.2,Joint+3.),At(Wall,10.2,Joint+1.),At(0.,11.9,Joint+3.),At(0.,11.9,Joint+1.3),1.1);
            }
        }
        if(DualMS && Cabinet==0) continue;
        return;
    }
}
