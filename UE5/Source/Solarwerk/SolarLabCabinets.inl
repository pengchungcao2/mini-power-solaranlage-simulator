// Inside DeviceBody: centimetres, +X towards the back, +Y to the right.
// Illustration only. The physical connector count need not equal the tracker
// count. AC-coupled cabinets have no direct panel leads.
{
    const bool One=IsTrial("solakonone"),Maxxi=IsTrial("maxxicharge5v2");
    const bool EET=IsTrial("solmate3"),Hoy=IsTrial("msa2");
    const bool First=IsTrial("sb1"),AC2=IsTrial("sb2ac"),Pro2=IsTrial("sb2pro");
    const bool Hyper=IsTrial("hallhyper2000"),Hub12=IsTrial("pvhub1200"),Hub20=IsTrial("pvhub2000");
    if(One || Maxxi || Hoy || EET || First || AC2 || Pro2 || Hyper || Hub12 || Hub20)
    {
        const double Edge=TW*.5,Front=-TD*.5,Back=TD*.5,TopZ=Plinth+TH;
        // The extra depth of the CCU lid needs clearance behind the rear
        // stand posts. Keep all four feet above the original plinth.
        const double Bias=Maxxi?-4.:0.;
        for(double K:{-1.,1.}) for(double L:{-1.,1.})
            Block(Bias+K*(Back-(Maxxi?7.:4.)),L*(Edge-4.),Plinth+.5,3.8,3.5,1.,Rubber);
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
        if(One)
        {
            // WF2000M: plain face, one status mark, finned top and sides.
            Case(-2.8,0.,Plinth+.5+TH*.5,TD-5.6,TW-1.6,TH-1.,.68,0x35383e);
            Block(Front+.47,0.,Plinth+.5+TH*.5,1.,TW,TH-1.,0x44484d);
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
            Block(-11.39,12.1,TopZ+.21,2.38,10.94,.18,Screen);
            for(int J=0;J<5;J++)Block(-11.39,10.4+J*.8,TopZ+.32,.94,.46,.12,Light);
            Beam(At(-11.3,-16.5,TopZ),At(-11.3,-16.5,TopZ+.31),2.11,Silver,true);
            for(int J=0;J<4;J++)SidePair(J,Back-3.14,-Edge+1.4,TopZ-3.3-J*3.4,1.31,.72);
            SideAC(Back-3.14,Edge-1.4,TopZ-6.4,false);
            SideAC(Back-3.14,Edge-1.4,Plinth+7.1,true);
            Beam(At(Back-4.5,-Edge+1.4,Plinth+8.8),At(Back-4.5,-Edge-3.,Plinth+8.8),1.2,Seal,true);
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
            for(int J=0;J<3;J++){
                const double V=Plinth+16.1-J*5.2;
                for(double D:{-1.,1.}){
                    Beam(At(RearX,D*10.5,V),At(RearX+1.16,D*10.5,V),2.,D<0.?Silver:0xa55239,true);
                    Beam(At(RearX+1.,D*10.5,V),At(RearX+1.4,D*10.5,V),1.68,Seal,true);
                    if(J<B.count)Cord(At(RearX+1.36,D*10.5,V),At(27.,D*9.,V+1.),At(26.,Socket(J),60.),At(2.,Socket(J),63.4),.55);
                }
            }
            for(double K:{-1.,1.})Beam(At(RearX,K*6.,Plinth+5.7),At(RearX+1.4,K*6.,Plinth+5.7),3.7,Seal,true);
            for(double K:{-12.8,0.,6.3,12.8})
                Beam(At(Bias+17.,K,Joint+4.5),At(Bias+19.,K,Joint+4.5),K?3.2:5.58,Seal,true);
            Cord(At(RearX+1.37,-6.,Plinth+5.7),At(24.,-5.,Plinth+6.),At(23.,-11.,Joint+4.),At(Bias+18.,-12.8,Joint+4.5),1.14);
            Beam(At(Bias+19.,-7.9,Joint+5.1),At(Bias+19.,-7.9,Joint+13.7),.97,Carbon,true);
        }
        else if(EET || Hoy)
        {
            const double CenterZ=Plinth+TH*.5+.5;
            Case(0.,0.,CenterZ,TD,TW,TH-1.,Hoy?1.32:2.3,Hoy?0xc6c9cd:Graphite);
            if(Hoy){
                // MS-A2 manual, product overview: black end caps, two marked
                // keys, three status lamps, then a four-bar battery symbol.
                // https://www.hoymiles.com/statics/5/hoymiles/picture/User-Manual_MS_A2_Global_EN_REV1.4.pdf
                for(double V:{Plinth+1.48,TopZ-.48})Case(0.,0.,V,TD+.04,TW+.04,.96,.41,Carbon);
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
                Block(0.,-Edge-.04,TopZ-23.7,11.8,.14,9.85,Silver);
                Block(0.,-Edge-.12,TopZ-23.7,11.35,.09,9.4,0xbec1c5);
                SideAC(2.1,-Edge,TopZ-10.,false);
                SideAC(-3.1,-Edge,TopZ-13.4,true);
                Beam(At(Back,0.,Plinth+11.7),At(Back+.81,0.,Plinth+11.7),3.52,Steel,true);
            } else {
                Cap(Front+.78,0.,CenterZ,2.,TW,TH-1.,2.,Pearl);
                Mark("EET",Front-.41,0.,Plinth+6.5,1.98,0.,Steel);
                Block(1.5,Edge,Plinth+17.2,8.2,.26,24.,Seal);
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
        else if(First || AC2 || Pro2)
        {
            const double Width=TW*(First?.643:.717),Rise=TH-1.;
            const double Crease=Rise*(First?.665:.55),GlassH=First?.6:2.;
            const double Lower=Plinth+1.,Upper=Rise-Crease-GlassH;
            const double Belt=Lower+Crease+.5*GlassH;
            Case(.52,0.,TopZ-Rise*.5,TD-2.08,TW,Rise,.53,0x51545b);
            PressedSheet(Front+.75,0.,Lower+Crease*.5,Width,Crease,-1.5/Crease,0x50535a);
            PressedSheet(Front+.75,0.,TopZ-Upper*.5,Width,Upper,1.5/Upper,First?0x777980:0x99989a);
            Block(Front,0.,Belt,.22,Width,GlassH,Screen);
            for(double D:{-1.,1.}){
                const double Wing=(TW-Width)*.5;
                for(int J=0;J<8;J++){
                    const double U=(J+.5)*.125;
                    const double H=Crease*(1.-U),V=Upper*(1.-U),Y=D*(Width*.5+Wing*U);
                    PressedSheet(Front+.75*(1.+U),Y,Lower+H*.5,Wing*.126,H,-1.5/Crease,0x50535a);
                    PressedSheet(Front+.75*(1.+U),Y,TopZ-V*.5,Wing*.126,V,1.5/Upper,First?0x777980:0x99989a);
                    Block(Front+1.5*U,Y,Lower+(Rise+H-V)*.5,.25,Wing*.126,Rise-H-V+.03,0x6c7077);
                }
                Block(0.,D*(Edge-3.3),TopZ,.73*TD,2.75,.12,Steel);
            }
            if(First){
                // The original E1600 uses a small pill in the sloped silver
                // panel above the fold. Put the key and lamps on its surface.
                const double KeyX=Front+1.5*(2.04-GlassH*.5)/Upper-.21;
                Cap(KeyX,0.,Belt+2.04,.42,5.78,1.62,.77,Steel);
                for(int J=-2;J<=2;J++)Disk(KeyX-.2,J*.63-.6,Belt+2.04,.09,.32,Light);
                Disk(KeyX-.19,1.97,Belt+2.04,.15,1.1,Screen);
                Disk(KeyX-.33,1.97,Belt+2.04,.08,.82,Silver);
                Mark("ANKER",Front+1.33-1.5*10.6/Crease,0.,Lower+10.6,2.,-1.5/Crease,Pearl);
                Mark("S O L I X",Front+1.33-1.5*8.6/Crease,0.,Lower+8.6,1.,-1.5/Crease,Pearl);
                Block(0.,-Edge,Lower+16.1,18.,.32,5.,Carbon);
                for(int J=0;J<3;J++)SidePair(J==2?-1:J,(1-J)*5.6,-Edge,Lower+16.1,1.22,0.);
            } else {
                Block(Front-.16,0.,Belt,.14,23.3,.3,Light);
                for(double D:{-1.,1.}){
                    Disk(Front-.11,D*15.1,Belt,.17,1.12,Light);
                    Block(-3.1,D*Edge,TopZ-4.4,11.8,.2,3.17,Seal);
                    Block(8.3,D*Edge,TopZ-Rise*.5,7.1,.38,Rise-.27,Carbon);
                }
                Mark("ANKER",Front+1.3-4.35/Upper,0.,TopZ-2.9,2.,1.5/Upper,Pearl);
                Mark("S O L I X",Front+1.3-7.05/Upper,0.,TopZ-4.7,1.,1.5/Upper,Pearl);
                Mark(AC2?"SOLARBANK 2 AC":"SOLARBANK 2 PRO",Front+1.34-1.5*2.4/Crease,0.,Lower+2.4,.66,-1.5/Crease,Pearl);
                for(int J=-17;J<=17;J++)Block(Back+.36,J*1.2,TopZ-Rise*.5,.92,.32,Rise-.9,Steel);
                for(int J=0;J<TrialModel->inputs;J++)
                {
                    const double Drop=AC2 ? 7.2*(J+1) : 3.4+5.*J;
                    SidePair(J,8.3,-Edge-.18,TopZ-Drop,1.3,.9);
                }
                SideAC(8.3,Edge,TopZ-6.9,false);
                SideAC(8.3,Edge,Lower+8.5,true);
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
                for(double K:{-1.,1.})Block(K*5.7,D*18.,Joint-5.7,.74,.72,4.,Alloy);
                Block(0.,D*18.,Joint-7.6,12.06,.83,.88,Alloy);
                Block(0.,D*18.,Joint-7.6,8.09,1.14,1.24,Carbon);
            }
            Mark("ZENDURE",-10.15,0.,Plinth+1.+H*.519,1.64,0.,Pearl);
            Mark(Hub12?"AB 1000":"AB 2000",-10.15,0.,Plinth+1.+H*.127,.86,0.,Pearl);
            if(Hyper){
                Case(0.,0.,Joint+3.9,TD,TW,7.8,.85,0x95999f);
                Block(0.,0.,Joint+.45,TD-.38,TW-.38,.88,Graphite);
                for(int J=-16;J<=16;J++)Block(0.,J,TopZ-.04,TD-3.3,.32,.16,0x81878d);
                Mark("ZENDURE",Front-.17,-11.1,Joint+3.8,1.09,0.,Pearl);
                Cap(Front-.09,2.3,Joint+3.8,.19,11.2,.93,.42,Seal);
                for(int J=0;J<5;J++)Block(Front-.23,-1.6+1.95*J,Joint+3.8,.14,1.7,.27,Light);
                Disk(Front,13.5,Joint+3.8,.25,2.43,Carbon);
                for(int J=0;J<4;J++)for(double D:{-1.,1.}){
                    const double Y=(J-1.5)*4.3,Z=Joint+3.9+D*1.3;
                    Beam(At(Back,Y,Z),At(Back+1.15,Y,Z),1.81,D>0.?0xa84b3a:Carbon,true);
                    if(J<B.count)Cord(At(Back+1.15,Y,Z),At(16.,Y,Z),At(17.,Socket(J),62.),At(2.,Socket(J),63.4),.49);
                }
                Beam(At(Back,13.3,Joint+3.9),At(Back+1.93,13.3,Joint+3.9),3.4,Seal,true);
                Beam(At(Back,-13.8,Joint+3.9),At(Back+5.64,-13.8,Joint+3.9),1.29,Carbon,true);
            } else {
                constexpr double Wall=-8.02;
                const double FX=Wall-3.2;
                Case(Wall,0.,TopZ-12.3,6.4,TW,24.6,1.17,Hub20?0x70747b:0x43474d);
                for(int J=0;J<4;J++)Block(FX,0.,TopZ-19.9+J*4.9,.14,TW-1.7,.19,Graphite);
                for(double K:{-1.,1.}){
                    Block(Wall+3.3,K*12.9,TopZ-14.9,.69,2.39,29.4,Steel);
                    for(double V:{1.4,11.9,23.2})Pin(FX-.08,K*(Edge-1.4),TopZ-V,.73);
                }
                Mark("ZENDURE",FX-.15,0.,TopZ-12.1,1.52,0.,White);
                Mark(Hub20?"HUB 2000":"HUB 1200",FX-.15,0.,TopZ-13.8,.77,0.,Pearl);
                for(int J=-1;J<=1;J++)Disk(FX-.06,1.4*J,TopZ-16.7,.12,.43,Light);
                Block(FX-.11,0.,TopZ-18.2,.18,1.56,.89,0x46aa8e);
                for(int J=0;J<2;J++)SidePair(J,Wall,-Edge,TopZ-6.4-J*11.3,0.,2.7);
                SidePair(-1,Wall,Edge,TopZ-7.1,0.,2.7);
                Beam(At(Wall,10.2,Joint+5.),At(Wall,10.2,Joint+3.),2.84,Carbon,true);
                Beam(At(0.,11.9,Joint),At(0.,11.9,Joint+1.32),3.03,Carbon,true);
                Cord(At(Wall,10.2,Joint+3.),At(Wall,10.2,Joint+1.),At(0.,11.9,Joint+3.),At(0.,11.9,Joint+1.3),1.1);
            }
        }
        return;
    }
}
