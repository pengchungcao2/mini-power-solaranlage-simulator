// Trial microinverters in rack centimetres. The rear plane is X=15.
// Each trial's connector orientation is drawn in DeviceBody.
{
    const double FrontX=15.-TD;
    const double CX=Deye?3.425:0.,CoverW=TW-2.*CX;
    const double CoverH=Deye || Stream800?TH:Neo?20.9:EZ?17.7:16.3;
    const double Shoulder=44.+CoverH*.5;
    const double Relief=Deye?1.58:Neo?.84:.68;
    Cap(15.-(TD-Relief)*.5,CX,44.,TD-Relief,CoverW,CoverH,.87,Deye?0x919599:Stream800?Silver:Carbon);
    auto Eye=[&](double Y,double Z,double Size){
        Disk(FrontX+.06,Y,Z,.12,Size,Seal);
        Disk(FrontX-.05,Y,Z,.053,Size*.49,Light);
    };
    // The Q0 and STREAM dimensions exclude the folded top hanger.
    auto Ear=[&](double Y,double W,double H,int Tone){
        for(double K:{-1.,1.})Block(14.63,Y+K*W*.372,Shoulder+H*.5-.25,.71,W*.256,H+.5,Tone);
        Block(14.62,Y,Shoulder+H-.44,.72,W*.58,.88,Tone);
        Block(14.62,Y,Shoulder+.34,.72,W*.58,.68,Tone);
    };
    if(Stream800){
        // EF-PS-800. Vertical fins, folded bridge, left AC lead and a
        // short right antenna. The two DC pairs plug in from underneath.
        // https://manuals.ecoflow.com/eu/product/stream-microinverter?lang=de_DE
        const double BaseZ=44.-TH*.5;
        for(double K:{-1.,1.}){
            Block(14.63,K*5.99,Shoulder+1.91,.72,1.97,4.59,Alloy);
            Block(14.63,K*8.92,Shoulder+1.91,.72,2.16,4.59,Alloy);
            Block(14.63,K*7.4,Shoulder+.34,.72,1.12,1.,Alloy);
            for(double L:{-1.,1.})Pin(FrontX+Relief,K*11.83,44.+L*8.16,.54);
        }
        Block(14.63,0.,Shoulder+3.54,.72,10.22,1.32,Alloy);
        for(int J=-12;J<=12;++J){
            const double Y=.9*J;
            if(std::abs(J)<=7){
                Block(FrontX+.35,Y,BaseZ+13.04,.74,.3,9.33,Alloy);
                Block(FrontX+.35,Y,BaseZ+2.42,.74,.3,4.23,Alloy);
            }else Block(FrontX+.35,Y,44.,.74,.3,17.42,Alloy);
        }
        Cap(FrontX+.39,0.,BaseZ+6.5,.65,12.9,3.12,.33,Steel);
        Mark("ECOFLOW",FrontX-.018,0.,BaseZ+6.5,1.06,0.,Pearl);
        Block(15.05,0.,44.,.12,12.8,7.6,Pearl);
        Eye(-9.8,BaseZ+.56,.61);
        Beam(At(13.,12.51,49.),At(13.,16.6,49.),1.13,Carbon,true);
        Beam(At(13.,-12.47,49.),At(13.,-14.68,49.),2.2,Seal,true);
        const auto Bend=At(10.,-21.42,39.);
        Cord(At(13.,-14.6,49.),At(13.,-21.2,49.),At(11.,-21.42,46.),Bend,.89,12);
        Beam(Bend,At(10.,-21.42,36.8),1.52,Graphite,true);
        Beam(At(10.,-21.42,36.91),At(10.,-21.42,33.56),2.12,Seal,true);
        if(B.count>0 && Ready){
            const auto Lower=At(11.,-6.,19.5);
            Cord(At(10.,-21.42,33.57),At(10.,-21.42,22.),At(11.,-14.,19.5),Lower,.97);
            Cord(Lower,At(11.,8.,19.5),At(14.,16.,12.),At(14.,16.,4.18),.97);
            Block(14.,16.,4.18,6.6,3.34,3.21,Carbon);
        }
        for(int J=0;J<2;++J){
            const auto Jack=solar::routing::hmsTail(B,J);
            const auto Out=Rot.RotateVector(FVector::RightVector)*Jack.sign();
            for(int K:{-1,1}){
                const double Y=(J?3.5:-3.5)+K*1.75;
                Beam(At(13.,Y,BaseZ+.14),At(13.,Y,BaseZ-1.25),1.78,Seal,true);
                Beam(At(13.,Y,BaseZ-1.23),At(13.,Y,BaseZ-3.45),1.42,Carbon,true);
                Beam(At(13.,Y,BaseZ-3.42),At(13.,Y,BaseZ-3.54),.83,K>0?Steel:Iron,true);
                if(!Ready || !UsedInput(J))continue;
                const auto End=At(-3.,Jack.face(K),Jack.z(K));
                const auto Tail=End-Out*HMSLength(K>0);
                Cord(At(13.,Y,BaseZ-3.54),At(13.,Y,21.+K),Tail-Out*8.,Tail,.58,14);
                HMSConnector(End,Out,Rot.RotateVector(FVector::UpVector),K>0,K>0);
            }
        }
        return;
    }else if(Deye){
        // SUN-M60/80/100G4-EU-Q0. The relay is a separate black housing. The
        // main casting is aluminium throughout, with uninterrupted fins.
        for(double K:{-1.,1.})Block(14.63,CX+K*1.64,Shoulder+1.93,.7,2.27,4.36,Iron);
        Block(14.63,CX,Shoulder+.86,.7,1.32,2.1,Iron);
        for(int J=-9;J<=9;++J)
            Block(FrontX+.82,CX+1.03*J,44.,1.64,.18,18.75,0xd3d5d6);
        for(double S:{-1.,1.}){
            for(int J=-8;J<=8;++J)
                Block(FrontX+.96,CX+S*9.91,44.+J*1.01,1.42,1.29,.17,0xbec4c7);
            for(double K:{-1.,1.})Pin(FrontX+.21,CX+S*9.91,44.+K*8.02,.52);
        }
        Block(FrontX+.88,CX,52.3,1.5,18.95,.16,Steel);
        Cap(13.,-10.6,47.,3.7,6.85,10.,.57,Seal);
        Cap(11.15,-10.6,47.,.28,5.91,7.44,.34,0x292c2e);
        Block(13.,-12.47,41.54,2.52,3.11,2.54,Seal);
        for(double S:{-1.,1.}) {
            Block(11.91,-7.2,47.+S*2.15,1.22,1.95,.82,Iron);
            Pin(11.27,-7.2,47.+S*2.15,.62);
        }
        Block(15.05,CX,44.,.12,14.7,8.7,Pearl);
        Disk(FrontX+Relief,-3.18,48.4,Relief,.94,Alloy);
        Eye(-3.18,48.4,.74);
    }else{
        const double EarY=7.1;
        for(double S:{-1.,1.}){
            if(Neo)Ear(S*EarY,5.6,TH-CoverH,Seal);
            else if(EZ){
                // Central open notch above a carrying slot.
                Block(14.63,S*7.08,Shoulder+.86,.57,4.52,2.39,Seal);
                Block(14.63,S*4.02,Shoulder+3.03,.57,7.24,2.14,Seal);
            }
            else{
                Block(14.61,S*6.1,Shoulder+1.42,.51,7.8,3.54,Silver);
                Disk(14.32,S*6.1-.72,Shoulder+1.41,.11,1.46,Steel);
                Block(14.27,S*6.1+.08,Shoulder+1.41,.11,1.37,.64,Steel);
                Block(14.26,S*6.1+.76,Shoulder+1.41,.12,.43,1.87,Steel);
            }
            for(int J=-1;J<=1;++J)
                Pin(FrontX+Relief,S*(TW*.5-.7),44.+J*(CoverH*.5-1.42),.59);
        }
        if(Neo)Block(14.63,0.,Shoulder+TH-CoverH-.43,.72,2.*EarY,.81,Seal);
        if(EZ){
            Block(14.63,0.,Shoulder+.07,.57,10.3,.67,Seal);
            Block(14.63,0.,Shoulder+2.18,.57,1.31,.45,Seal);
        }
        if(Neo){
            // Growatt NEO 800M-X EU manual §3.3: two vertical fin banks,
            // a diagonal left bank and relief under the top-left wordmark.
            Cap(FrontX+.68,0.,44.,.4,25.5,19.6,.7,0x32383d);
            for(int J=0;J<16;++J)
                Block(FrontX+.27,-1.7+.79*J,44.,.54,.31,18.76,0x454b50);
            for(int J=0;J<17;++J){
                const double T=J*1.31;
                Beam(At(FrontX+.29,-10.31+std::max(0.,T-14.9),34.63+std::min(T,14.9)),
                     At(FrontX+.29,-10.31+std::min(7.78,T+.81),34.63+std::max(0.,T-6.97)),.39,SlateGrey,true);
            }
            Cap(FrontX+.27,-6.45,51.58,.55,7.83,3.88,.39,0x292f33);
            Mark("GROWATT",FrontX-.055,-6.45,51.58,.72,0.,White);
        }else if(EZ){
            // APsystems EZ1-M. Bevelled shield and paired cast traces.
            Cap(FrontX+.47,0.,44.,.51,23.7,15.8,.57,0x343b40);
            Cap(FrontX+.13,0.,43.76,.29,18.6,12.5,2.16,0x23292e);
            for(double S:{-1.,1.}){
                for(int J=0;J<4;++J){
                    Block(FrontX+.14,S*10.34,39.6+J*3.4,.19,2.69,.16,Steel);
                    Disk(FrontX+.07,S*8.93,39.6+J*3.4,.12,.43,Steel);
                }
                for(double K:{-1.,1.})Block(FrontX,S*5.31,43.76+K*4.3,.13,3.8,.17,SlateGrey);
            }
            // EMEA EZ1-M: blue face label, white manufacturer and series.
            Cap(FrontX-.092,0.,43.76,.18,17.42,8.48,.57,0x294a9e);
            Mark("APSYSTEMS",FrontX-.27,0.,46.32,.81,0.,White);
            Mark("MICROINVERTER",FrontX-.27,-4.24,44.11,.79,0.,White);
            Mark("SERIES",FrontX-.27,-4.24,42.56,1.12,0.,White);
            Mark("EZ1",FrontX-.31,4.23,43.32,2.24,0.,White);
            Disk(FrontX+.26,7.5,50.43,.27,.87,Iron);
            Eye(7.5,50.43,.73);
        }else{
            // Envertech EVT800-B. Stepped shield, six support bosses and
            // a low centred indicator, with a vented rear plate.
            Cap(FrontX+.44,0.,44.,.54,25.6,15.4,.46,0x30363c);
            Cap(FrontX+.1,0.,44.,.23,18.8,13.6,.39,0x23282d);
            Cap(FrontX+.13,0.,44.,.22,23.6,7.88,1.56,0x23282d);
            for(double S:{-1.,1.}){
                for(int J=-1;J<=1;++J)Disk(FrontX+.02,S*8.,44.+J*4.91,.16,.79,Iron);
                for(int J=0;J<4;++J)Block(FrontX+.1,S*11.,37.62+J*.5,.21,2.1,.21,Iron);
                for(int J=0;J<14;++J)Block(14.99,S*(1.5+J*.76),44.,.21,.25,14.5,Iron);
            }
            Block(FrontX-.08,0.,41.14,.14,15.92,4.91,Seal);
            Mark("ENVERTECH",FrontX-.22,0.,42.23,.84,0.,Pearl);
            for(int J=0;J<3;++J)Block(FrontX-.18,-2.14,41.-J*.57,.09,8.-J*.62,.18,Steel);
            Eye(0.,45.08,.82);
            // Side DC pairs remain in DeviceBody. The AC cable exits low on
            // the right, with a separate horizontal antenna above both pairs.
            Beam(At(13.,TW*.5,38.39),At(13.,TW*.5+7.,38.39),1.08,Seal,true);
            Beam(At(13.,TW*.5+7.,38.39),At(13.,TW*.5+11.1,38.39),2.37,Carbon,true);
            Beam(At(13.,TW*.5,48.39),At(13.,TW*.5+9.3,48.39),.72,Carbon,true);
        }
    }
}
